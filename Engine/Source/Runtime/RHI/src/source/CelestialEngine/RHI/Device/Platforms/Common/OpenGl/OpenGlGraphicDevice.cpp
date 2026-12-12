//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Device/Platforms/Common/OpenGl
// File: OpenGlGraphicDevice.cpp
// Created by: Catalin Chirosca
// Created: 2026-08-30
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include "CelestialEngine/RHI/Device/Platforms/Common/OpenGl/OpenGlGraphicDevice.hpp"
#include "CelestialEngine/RHI/Conversion/Platforms/Common/OpenGl/OpenGlConversion.hpp"
#include "CelestialEngine/RHI/Buffer/Platforms/Common/OpenGl/OpenGlBuffer.hpp"
#include "CelestialEngine/RHI/Command/Command.hpp"
#include "CelestialEngine/RHI/Pipeline/Platforms/Common/OpenGl/OpenGlPipelineState.hpp"
#include "CelestialEngine/RHI/Shader/Platforms/Common/OpenGl/OpenGlShaderModule.hpp"
#include "CelestialEngine/RHI/Texture/Platforms/Common/OpenGl/OpenGlSampler.hpp"
#include "CelestialEngine/RHI/Texture/Platforms/Common/OpenGl/OpenGlTexture.hpp"
#include "CelestialEngine/Tools/Tools.hpp"

#include <glad/glad.h>

#include <cassert>
#include <string_view>

namespace CE::RHI {

namespace {

/**
 * @brief Applies the pass' load actions, which in OpenGL amounts to one glClear with the bits the Clear actions ask for
 */
void ApplyLoadActions(const RenderPassDescriptor& descriptor) {
	auto clearMask = BufferBit::None;
	bool clears = false;

	// Only attachment 0 is reachable while every target is the default framebuffer; several attachments would need
	// glClearBufferfv per index, since glClearColor holds a single colour for all of them
	if (descriptor.colorCount > 0 and descriptor.colors[0].loadAction == Types::LoadAction::Clear) {
		const auto& color = descriptor.colors[0].clearColor;
		glClearColor(color.r, color.g, color.b, color.a);

		clearMask = BufferBit::Color;
		clears = true;
	}

	if (descriptor.depth.enabled and descriptor.depth.loadAction == Types::LoadAction::Clear) {
		glClearDepthf(descriptor.depth.clearDepth);
		glClearStencil(static_cast<GLint>(descriptor.depth.clearStencil));

		// The stencil bit is harmless when the framebuffer has no stencil buffer: GL ignores bits it cannot honour
		clearMask = clearMask | BufferBit::Depth | BufferBit::Stencil;
		clears = true;
	}

	if (not clears)
		return;

	// glClear obeys the write masks and the scissor test, so a depth mask left false by the previous frame's pipeline
	// would make the depth clear do nothing at all, in silence. They are forced rather than saved and restored:
	// reading GL state back with glGet stalls the pipeline, and a pass is entitled to start from the defaults
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glDepthMask(GL_TRUE);
	glStencilMask(0xFF);
	glDisable(GL_SCISSOR_TEST);

	glClear(static_cast<GLbitfield>(ToInt(clearMask)));
}

}

OpenGlGraphicDevice::OpenGlGraphicDevice() {
	// Read once: the driver's answer cannot change while the context lives. glGetStringi, one name at a time, is the
	// core profile's way; the single GL_EXTENSIONS string of older versions is an error there
	GLint extensionCount = 0;
	glGetIntegerv(GL_NUM_EXTENSIONS, &extensionCount);
	for (GLint i = 0; i < extensionCount; ++i) {
		// ReSharper disable once CppTooWideScopeInitStatement
		const std::string_view extension = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i)));
		if (extension == "GL_EXT_texture_compression_s3tc")
			_hasS3tc = true;
		else if (extension == "GL_ARB_texture_compression_bptc")
			_hasBptc = true;
		else if (extension == "GL_KHR_texture_compression_astc_ldr")
			_hasAstc = true;
	}

	// A core feature is not listed as an extension: from 4.2 BPTC is simply there
	GLint major = 0;
	GLint minor = 0;
	glGetIntegerv(GL_MAJOR_VERSION, &major);
	glGetIntegerv(GL_MINOR_VERSION, &minor);
	if (major > 4 or (major == 4 and minor >= 2))
		_hasBptc = true;
}

OpenGlGraphicDevice::~OpenGlGraphicDevice() {
	if (_frameBuffer != 0)
		glDeleteFramebuffers(1, &_frameBuffer);

	// Generated all at once, so the first name says whether there is anything to delete
	if (_uniformBuffers[0] != 0)
		glDeleteBuffers(static_cast<GLsizei>(_uniformBuffers.size()), _uniformBuffers.data());
}

std::shared_ptr<I_ShaderModule> OpenGlGraphicDevice::CreateShaderModule(const ShaderModuleDescriptor& descriptor) {
	// The module has logged why when it is not valid: the caller only has to know there is none
	auto shaderModule{std::make_shared<OpenGlShaderModule>(descriptor)};
	if (not shaderModule->IsValid()) [[unlikely]]
		return nullptr;

	return shaderModule;
}

std::shared_ptr<I_PipelineState> OpenGlGraphicDevice::CreatePipelineState(const PipelineDescriptor& descriptor) {
	if (not descriptor.HasShaders()) [[unlikely]] {
		CE_CORE_ERROR("OpenGlGraphicDevice::CreatePipelineState: A shader is missing, so there is no pipeline to build");
		return nullptr;
	}

	return std::make_shared<OpenGlPipelineState>(descriptor);
}

std::shared_ptr<I_IndexBuffer> OpenGlGraphicDevice::CreateIndexBuffer(const std::span<const u32> indices) {
	return std::make_shared<OpenGlIndexBuffer>(indices.data(), indices.size());
}

std::shared_ptr<I_VertexBuffer> OpenGlGraphicDevice::CreateVertexBuffer(const std::span<const f32> data, const BufferLayout& layout) {
	return std::make_shared<OpenGlVertexBuffer>(data.data(), data.size(), layout);
}

std::shared_ptr<I_Texture> OpenGlGraphicDevice::CreateTexture(const TextureDescriptor& descriptor) {
	return std::make_shared<OpenGlTexture>(descriptor);
}

std::shared_ptr<I_Sampler> OpenGlGraphicDevice::CreateSampler(const SamplerDescriptor& descriptor) {
	return std::make_shared<OpenGlSampler>(descriptor);
}

std::unique_ptr<I_CommandEncoder> OpenGlGraphicDevice::BeginRenderPass(const RenderPassDescriptor& descriptor) {
	assert(descriptor.colorCount <= Types::MAX_COLOR_ATTACHMENTS and "OpenGlGraphicDevice::BeginRenderPass: More colour attachments than the APIs allow.");

	if (descriptor.width == 0 or descriptor.height == 0) [[unlikely]] {
		// A zero-sized pass is what a minimised window produces; drawing into it is wasted work, not an error
		CE_CORE_WARN("OpenGlGraphicDevice::BeginRenderPass: The render area is {}x{}; the pass is skipped.", descriptor.width, descriptor.height);
		return nullptr;
	}

	if (descriptor.colors[0].target == nullptr and descriptor.depth.target == nullptr) {
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}
	else {
		// One framebuffer object, re-attached per pass, rather than one per target combination. Attaching is cheap and
		// a cache keyed on the attachments would have to be invalidated on every resize - which, since a resize
		// replaces the textures, is exactly when it would be most likely to hand back a dangling id
		if (_frameBuffer == 0)
			glGenFramebuffers(1, &_frameBuffer);

		glBindFramebuffer(GL_FRAMEBUFFER, _frameBuffer);

		std::array<GLenum, Types::MAX_COLOR_ATTACHMENTS> drawBuffers{};
		for (u32 i = 0; i < descriptor.colorCount; ++i) {
			const auto* const target_i = descriptor.colors[i].target;
			const auto nativeTexture = target_i ? static_cast<const OpenGlTexture*>(target_i)->GetTexture() : 0;

			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, nativeTexture, 0);
			drawBuffers[i] = GL_COLOR_ATTACHMENT0 + i;
		}
		glDrawBuffers(static_cast<GLsizei>(descriptor.colorCount), drawBuffers.data());

		const auto* const depthTarget = descriptor.depth.enabled ? descriptor.depth.target : nullptr;
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTarget ? static_cast<const OpenGlTexture*>(depthTarget)->GetTexture() : 0, 0);

		// Checked every pass, not once: the attachments change with every resize, and an incomplete framebuffer draws
		// nothing while reporting no GL error at all
		if (const auto status = glCheckFramebufferStatus(GL_FRAMEBUFFER); status != GL_FRAMEBUFFER_COMPLETE) [[unlikely]] {
			CE_CORE_WARN("OpenGlGraphicDevice::BeginRenderPass: The framebuffer is incomplete (0x{:}); the pass is skipped.", status);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			return nullptr;
		}
	}

	// On Metal an sRGB attachment always encodes what a pass writes, and blends on the decoded values. OpenGL does the
	// same only while GL_FRAMEBUFFER_SRGB is on, and that switch is global: turned on for a pass into an sRGB target,
	// off for everything else. Off matters as much as on: macOS can count the window's own framebuffer as sRGB, and
	// the composite, which encodes in its shader, would then be encoded twice. Before the load actions, because a
	// clear goes through the same conversion as a draw
	if (const auto* const colorTarget = descriptor.colors[0].target; colorTarget and Types::IsSrgb(colorTarget->GetFormat()))
		glEnable(GL_FRAMEBUFFER_SRGB);
	else
		glDisable(GL_FRAMEBUFFER_SRGB);

	ApplyLoadActions(descriptor);

	if (_uniformBuffers[0] == 0)
		glGenBuffers(static_cast<GLsizei>(_uniformBuffers.size()), _uniformBuffers.data());

	// Store actions have no OpenGL equivalent before 4.3's glInvalidateFramebuffer, and macOS stops at 4.1: the
	// results are always kept, whatever the descriptor asks for
	return std::make_unique<OpenGlCommandEncoder>(descriptor.width, descriptor.height, _uniformBuffers);
}

bool OpenGlGraphicDevice::SupportsTextureFormat(Types::PixelFormat format) const {
	switch (format) {
		// The sRGB variant comes from EXT_texture_sRGB, which every driver with S3TC has had since GL 2.1
		case Types::PixelFormat::BC3RGBAUnorm:
		case Types::PixelFormat::BC3RGBAUnormSrgb:
			return _hasS3tc;

		case Types::PixelFormat::BC7RGBAUnorm:
		case Types::PixelFormat::BC7RGBAUnormSrgb:
			return _hasBptc;

		case Types::PixelFormat::ASTC4x4RGBAUnorm:
		case Types::PixelFormat::ASTC4x4RGBAUnormSrgb:
			return _hasAstc;

		default:
			return ToOpenGl(format).internalFormat != 0;
	}
}

}
