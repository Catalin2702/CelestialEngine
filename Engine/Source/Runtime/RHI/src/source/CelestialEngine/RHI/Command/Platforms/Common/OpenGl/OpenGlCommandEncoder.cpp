//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Command/Platforms/Common/OpenGl
// File: OpenGlCommandEncoder.cpp
// Created by: Catalin Chirosca
// Created: 2026-08-30
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/RHI/Command/Platforms/Common/OpenGl/OpenGlCommandEncoder.hpp"
#include "CelestialEngine/RHI/Conversion/Platforms/Common/OpenGl/OpenGlConversion.hpp"
#include "CelestialEngine/RHI/Buffer/Platforms/Common/OpenGl/OpenGlBuffer.hpp"
#include "CelestialEngine/RHI/Command/Viewport.hpp"
#include "CelestialEngine/RHI/Texture/Platforms/Common/OpenGl/OpenGlSampler.hpp"
#include "CelestialEngine/RHI/Texture/Platforms/Common/OpenGl/OpenGlTexture.hpp"
#include "CelestialEngine/Tools/Tools.hpp"

#include <glad/glad.h>

#include <cassert>
#include <utility>


namespace CE::RHI {

static_assert(Types::MAX_TEXTURE_SLOTS <= 32, "OpenGlCommandEncoder::_boundSamplerSlots keeps one bit per texture slot in a u32!");

Viewport ToOpenGlViewport(const Viewport& viewport, const u32 targetHeight) {
	// Without the target's height there is nothing to measure against, and the only choices are a wrong answer and
	// the caller's own numbers. It keeps the caller's, and says so - a pass is never opened on a zero-sized area, so
	// this is a programming error rather than a state the engine reaches on its own.
	if (targetHeight == 0) [[unlikely]] {
		CE_CORE_WARN("ToOpenGlViewport: an OpenGL viewport needs the render target's height to flip the origin, but none was given; the y coordinate is left unflipped.");
		return viewport;
	}

	auto flipped = viewport;
	flipped.y = static_cast<f32>(targetHeight) - viewport.y - viewport.height;

	return flipped;
}

OpenGlCommandEncoder::OpenGlCommandEncoder(const u32 width, const u32 height, const std::span<const u32> uniformBuffers):
	_targetHeight(height),
	_uniformBuffers(uniformBuffers) {
	glGenVertexArrays(1, &_vaoID);

	// Bound for the encoder's whole life: every buffer binding below is recorded into it, and glDrawElements reads it.
	glBindVertexArray(_vaoID);

	glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
	glDepthRangef(0.f, 1.f);
}

OpenGlCommandEncoder::OpenGlCommandEncoder(OpenGlCommandEncoder&& other) noexcept:
	_topology(other._topology), _ended(other._ended), _vaoID(other._vaoID), _targetHeight(other._targetHeight),
	_indexCount(other._indexCount), _boundSamplerSlots(other._boundSamplerSlots), _uniformBuffers(other._uniformBuffers) {
	// The moved-from encoder must forget the name, otherwise its destructor deletes the vertex array we just took.
	other._vaoID = 0;
	other._ended = true;
}

OpenGlCommandEncoder& OpenGlCommandEncoder::operator = (OpenGlCommandEncoder&& other) noexcept {
	if (this == &other) [[unlikely]]
		return *this;

	if (_vaoID != 0)
		glDeleteVertexArrays(1, &_vaoID);

	_topology = other._topology;
	_vaoID = other._vaoID;
	_targetHeight = other._targetHeight;
	_indexCount = other._indexCount;
	_boundSamplerSlots = other._boundSamplerSlots;
	_ended = other._ended;
	_uniformBuffers = other._uniformBuffers;

	other._vaoID = 0;
	other._ended = true;

	return *this;
}

OpenGlCommandEncoder::~OpenGlCommandEncoder() {
	if (_vaoID == 0) [[unlikely]]
		return;

	// A pass that was never ended still has to leave the global state clean, or the next one inherits this VAO.
	if (not _ended)
		OpenGlCommandEncoder::End();

	glDeleteVertexArrays(1, &_vaoID);
}

void OpenGlCommandEncoder::SetPipelineState(const I_PipelineState& pipelineState) {
	assert(not _ended and "OpenGlCommandEncoder::SetPipelineState: The pass has already been ended!");
	assert(pipelineState.GetGraphicApi() == Types::GraphicsApi::OpenGL and "OpenGlCommandEncoder::SetPipelineState: The pipeline is not OpenGL based!");

	const auto& openGlPipeline = static_cast<const OpenGlPipelineState&>(pipelineState);

	// No command buffer to record into: Apply() issues the GL calls now and the driver keeps the state.
	openGlPipeline.Apply();

	// Kept as the engine's own enum rather than the GL constant: the conversion is one switch away and this keeps the
	// member meaningful in a debugger.
	_topology = openGlPipeline.GetDescriptor().topology;
}

void OpenGlCommandEncoder::SetIndexBuffer(const I_IndexBuffer& indexBuffer) {
	assert(not _ended and "OpenGlCommandEncoder::SetIndexBuffer: The pass has already been ended!");
	assert(indexBuffer.GetGraphicApi() == Types::GraphicsApi::OpenGL and "OpenGlCommandEncoder::SetIndexBuffer: The index buffer is not OpenGL based!");

	const auto& openGlIndexBuffer = static_cast<const OpenGlIndexBuffer&>(indexBuffer);

	// GL_ELEMENT_ARRAY_BUFFER is vertex array state, so this binding is recorded into _vaoID rather than being global.
	openGlIndexBuffer.BindBuffer();

	_indexCount = openGlIndexBuffer.GetCount();
}

void OpenGlCommandEncoder::SetVertexBuffer(const I_VertexBuffer& vertexBuffer) {
	assert(not _ended and "OpenGlCommandEncoder::SetVertexBuffer: The pass has already been ended!");
	assert(vertexBuffer.GetGraphicApi() == Types::GraphicsApi::OpenGL and "OpenGlCommandEncoder::SetVertexBuffer: The vertex buffer is not OpenGL based!");

	const auto& openGlVertexBuffer = static_cast<const OpenGlVertexBuffer&>(vertexBuffer);

	// glVertexAttribPointer reads whatever is bound to GL_ARRAY_BUFFER, so the buffer has to come first.
	openGlVertexBuffer.BindBuffer();
	std::ignore = openGlVertexBuffer.BindLayout(0);
}

void OpenGlCommandEncoder::SetViewport(const Viewport& viewport) {
	assert(not _ended and "OpenGlCommandEncoder::SetViewport: The pass has already been ended!");

	// The caller states the rectangle from the top of the target, which is the one convention every backend is given.
	// Turning it round is this backend's own business, and the height it needs came in with the pass.
	const auto [x, y, width, height, minDepth, maxDepth] = ToOpenGlViewport(viewport, _targetHeight);

	glViewport(
		static_cast<GLint>(x),
		static_cast<GLint>(y),
		static_cast<GLsizei>(width),
		static_cast<GLsizei>(height));

	glDepthRangef(minDepth, maxDepth);
}

void OpenGlCommandEncoder::SetFragmentTexture(const u32 slot, const I_Texture& texture) {
	assert(not _ended and "OpenGlCommandEncoder::SetFragmentTexture: The pass has already been ended!");
	assert(slot < Types::MAX_TEXTURE_SLOTS and "OpenGlCommandEncoder::SetFragmentTexture: The slot is past the last texture slot!");
	assert(texture.GetGraphicApi() == Types::GraphicsApi::OpenGL and "OpenGlCommandEncoder::SetFragmentTexture: The texture is not OpenGl based!");

	// A unit and a texture, nothing more. Which sampler2D reads this unit was settled when the program was linked
	// (OpenGlPipelineState), the same way the constant blocks were.
	glActiveTexture(GL_TEXTURE0 + slot);
	glBindTexture(GL_TEXTURE_2D, static_cast<const OpenGlTexture&>(texture).GetTexture());
}

void OpenGlCommandEncoder::SetFragmentSampler(u32 slot, const I_Sampler& sampler) {
	assert(not _ended and "OpenGlCommandEncoder::SetFragmentSampler: The pass has already been ended!");
	assert(slot < Types::MAX_TEXTURE_SLOTS and "OpenGlCommandEncoder::SetFragmentSampler: The slot is past the last texture slot!");
	assert(sampler.GetGraphicApi() == Types::GraphicsApi::OpenGL and "OpenGlCommandEncoder::SetFragmentSampler: The sampler is not OpenGL based!");

	// A unit, not a uniform: the sampler object attaches to texture unit `slot`, the one SetFragmentTexture bound the
	// texture to, and the shader's sampler2D reads that unit.
	glBindSampler(slot, static_cast<const OpenGlSampler&>(sampler).GetSampler());
	_boundSamplerSlots |= 1u << slot;
}

void OpenGlCommandEncoder::SetVertexConstants(const u32 slot, const std::span<const std::byte> data) {
	assert(not _ended and "OpenGlCommandEncoder::SetVertexConstants: The pass has already been ended!");
	assert(slot < Types::MAX_CONSTANT_SLOTS and "OpenGlCommandEncoder::SetVertexConstants: The slot is past the last constant slot!");

	_UploadConstants(slot, data);
}

void OpenGlCommandEncoder::SetFragmentConstants(const u32 slot, const std::span<const std::byte> data) {
	assert(not _ended and "OpenGlCommandEncoder::SetFragmentConstants: The pass has already been ended!");
	assert(slot < Types::MAX_CONSTANT_SLOTS and "OpenGlCommandEncoder::SetFragmentConstants: The slot is past the last constant slot!");

	_UploadConstants(OPENGL_FRAGMENT_CONSTANTS_FIRST_BINDING + slot, data);
}

void OpenGlCommandEncoder::DrawIndexed(const u32 indexCount, const u32 firstIndex, const u32 baseVertex) {
	assert(not _ended and "OpenGlCommandEncoder::DrawIndexed: The pass has already been ended!");
	assert(_topology != Types::PrimitiveTopology::None and "OpenGlCommandEncoder::DrawIndexed: No pipeline was set, so there is no primitive topology to draw with!");
	assert(_indexCount != 0 and "OpenGlCommandEncoder::DrawIndexed: No index buffer was set!");
	assert(static_cast<size_t>(firstIndex) + indexCount <= _indexCount and "OpenGlCommandEncoder::DrawIndexed: The draw reads past the end of the index buffer!");

	if (indexCount == 0) [[unlikely]]
		return;

	glDrawElementsBaseVertex(
		ToOpenGl(_topology),
		static_cast<GLsizei>(indexCount),
		// The index buffers are built from u32, so the type is fixed; it becomes encoder state the day u16 is allowed.
		GL_UNSIGNED_INT,
		OpenGlBufferOffset(firstIndex * static_cast<u32>(sizeof(u32))),
		static_cast<GLint>(baseVertex));
}

void OpenGlCommandEncoder::End() {
	if (_ended) [[unlikely]] {
		CE_CORE_WARN("OpenGlCommandEncoder::End: The pass has already been ended.");
		return;
	}

	// Everything here is global state that outlives the pass, and the ImGui layer draws right after us: leaving our
	// vertex array or program bound would silently become its starting state.
	glBindVertexArray(0);
	glUseProgram(0);

	// The same for the samplers: one left on a unit overrides the filtering of every texture bound there later.
	for (u32 slot = 0; slot < Types::MAX_TEXTURE_SLOTS; ++slot) {
		if (_boundSamplerSlots & (1u << slot))
			glBindSampler(slot, 0);
	}
	_boundSamplerSlots = 0;

	_ended = true;
}

void OpenGlCommandEncoder::_UploadConstants(const u32 binding, const std::span<const std::byte> data) const {
	assert(binding < _uniformBuffers.size() and "OpenGlCommandEncoder::_UploadConstants: The device gave this pass no buffer for that binding!");
	assert(not data.empty() and "OpenGlCommandEncoder::_UploadConstants: There are no constants to upload!");

	const auto buffer = _uniformBuffers[binding];

	glBindBuffer(GL_UNIFORM_BUFFER, buffer);

	// Re-specified rather than updated in place: the driver gives the buffer fresh storage and keeps the old one
	// alive for any draw still waiting to read it. That is the copy-at-call-time behaviour Metal's setVertexBytes
	// has, and what lets two draws in a row each see their own transform.
	glBufferData(GL_UNIFORM_BUFFER, static_cast<GLsizeiptr>(data.size()), data.data(), GL_STREAM_DRAW);

	// Bound by index, which is what the program's block was pointed at when it was linked.
	glBindBufferBase(GL_UNIFORM_BUFFER, binding, buffer);
}

}
