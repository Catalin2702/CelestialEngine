//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Device/Platforms/Common/OpenGl
// File: OpenGlGraphicDevice.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-30
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

#pragma once

#ifndef CE_RHI_DEVICE_OPENGLGRAPHICDEVICE_HPP
#define CE_RHI_DEVICE_OPENGLGRAPHICDEVICE_HPP

#include "CelestialEngine/RHI/Device/I_GraphicDevice.hpp"
#include "CelestialEngine/RHI/Conversion/Platforms/Common/OpenGl/OpenGlConversion.hpp"
#include "CelestialEngine/RHI/Upload/Platforms/Common/OpenGl/OpenGlUploadQueue.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"

#include <array>
#include <memory>


namespace CE::RHI {

class CE_RHI_API OpenGlGraphicDevice final: public I_GraphicDeviceBase<Types::GraphicsApi::OpenGL> {
public:
	/**
	 * @brief Deletes the device's framebuffer and uniform buffers
	 */
	~OpenGlGraphicDevice() override;

public:
	/**
	 * @brief Creates a shader module
	 * @param descriptor The stage and the engine's name for the shader
	 * @return std::shared_ptr<I_ShaderModule> The module; null when it does not compile
	 */
	[[nodiscard]] std::shared_ptr<I_ShaderModule> CreateShaderModule(const ShaderModuleDescriptor& descriptor) override;
	/**
	 * @brief Creates a pipeline state
	 * @param descriptor The shaders, vertex layout, blending and depth state
	 * @return std::shared_ptr<I_PipelineState> The pipeline; null when it cannot be built
	 */
	[[nodiscard]] std::shared_ptr<I_PipelineState> CreatePipelineState(const PipelineDescriptor& descriptor) override;
	/**
	 * @brief Creates an index buffer and uploads the indices
	 * @param indices The indices
	 * @return std::shared_ptr<I_IndexBuffer> The buffer
	 */
	[[nodiscard]] std::shared_ptr<I_IndexBuffer> CreateIndexBuffer(std::span<const u32> indices) override;
	/**
	 * @brief Creates a vertex buffer and uploads the vertices
	 * @param data The vertex data
	 * @param layout How the attributes are laid out
	 * @return std::shared_ptr<I_VertexBuffer> The buffer
	 */
	[[nodiscard]] std::shared_ptr<I_VertexBuffer> CreateVertexBuffer(std::span<const f32> data, const BufferLayout& layout) override;

	/**
	 * @brief Creates a texture
	 * @param descriptor Size, format, usage, mip levels and initial data
	 * @return std::shared_ptr<I_Texture> The texture
	 */
	[[nodiscard]] std::shared_ptr<I_Texture> CreateTexture(const TextureDescriptor& descriptor) override;

	/**
	 * @brief Creates a sampler
	 * @param descriptor Filters and address modes
	 * @return std::shared_ptr<I_Sampler> The sampler
	 */
	[[nodiscard]] std::shared_ptr<I_Sampler> CreateSampler(const SamplerDescriptor& descriptor) override;

public:
	/**
	 * @brief Opens a render pass
	 * @param descriptor The targets, load and store actions
	 * @return std::unique_ptr<I_CommandEncoder> The encoder that records the pass
	 */
	[[nodiscard]] std::unique_ptr<I_CommandEncoder> BeginRenderPass(const RenderPassDescriptor& descriptor) override;

public:
	/**
	 * @brief The queue textures are uploaded through: the CPU fallback, which copies at once
	 * @return I_UploadQueue& The device's OpenGlUploadQueue
	 */
	[[nodiscard]] I_UploadQueue& GetUploadQueue() override { return _uploadQueue; }

public:
	/**
	 * @brief Clip space runs from -1 at the near plane to 1 at the far one here; the projection matrix has to be built
	 *			for that range, and this is the only object that can say so without naming the API somewhere else
	 */
	[[nodiscard]] Types::ClipConvention GetClipConvention() const override { return Types::ClipConvention::NegativeOneToOne; }

private:
	std::array<u32, OPENGL_UNIFORM_BUFFER_BINDINGS> _uniformBuffers{};

	u32 _frameBuffer = 0;

	OpenGlUploadQueue _uploadQueue;
};

}

#endif //CE_RHI_DEVICE_OPENGLGRAPHICDEVICE_HPP
