//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Device
// File: I_GraphicDevice.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-29
// Updated by: Catalin Chirosca
// Updated: 2026-12-19
//

#pragma once

#ifndef CE_RHI_DEVICE_I_GRAPHICDEVICE_HPP
#define CE_RHI_DEVICE_I_GRAPHICDEVICE_HPP

#include "CelestialEngine/Types/Types.hpp"

#include <memory>
#include <span>


namespace CE::RHI {

class I_CommandEncoder;
struct RenderPassDescriptor;

class I_IndexBuffer;
class I_VertexBuffer;

struct PipelineDescriptor;
class I_PipelineState;

struct ShaderModuleDescriptor;
class I_ShaderModule;

class BufferLayout;

struct TextureDescriptor;
class I_Texture;

struct SamplerDescriptor;
class I_Sampler;

class I_UploadQueue;

class I_PipelineCache;

class I_GraphicDevice {
public:
	virtual ~I_GraphicDevice() = default;

public:
	/**
	 * @brief Creates the device of a graphics API
	 * @param api The API
	 * @return std::unique_ptr<I_GraphicDevice> The device; throws for an API the build lacks
	 */
	[[nodiscard]] static std::unique_ptr<I_GraphicDevice> MakeDevice(Types::GraphicsApi api);

public:
	/**
	 * @brief Produces one shader stage from the engine's name for it
	 * @param descriptor The stage and the engine's name for the shader
	 * @return std::shared_ptr<I_ShaderModule> The module; null - logged - when the shader is missing or does not compile
	 * @details Compiles it or looks it up, whichever the backend needs, and finds the artifact itself - which is why
	 *			the descriptor carries a name and not a source or a path. Shared, so the same module can back several
	 *			pipelines without paying for the compile again
	 */
	[[nodiscard]] virtual std::shared_ptr<I_ShaderModule> CreateShaderModule(const ShaderModuleDescriptor& descriptor) = 0;
	/**
	 * @brief Creates a pipeline state
	 * @param descriptor The shaders, vertex layout, blending and depth state
	 * @return std::shared_ptr<I_PipelineState> The pipeline; null - logged - when a shader is null, so the answer of a
	 *			CreateShaderModule that failed can be passed on unchecked and only the pipeline has to be looked at
	 */
	[[nodiscard]] virtual std::shared_ptr<I_PipelineState> CreatePipelineState(const PipelineDescriptor& descriptor) = 0;
	/**
	 * @brief Creates an index buffer and uploads the indices
	 * @param indices The indices
	 * @return std::shared_ptr<I_IndexBuffer> The buffer
	 */
	[[nodiscard]] virtual std::shared_ptr<I_IndexBuffer> CreateIndexBuffer(std::span<const u32> indices) = 0;
	/**
	 * @brief Creates a vertex buffer and uploads the vertices
	 * @param data The vertex data
	 * @param layout How the attributes are laid out
	 * @return std::shared_ptr<I_VertexBuffer> The buffer
	 */
	[[nodiscard]] virtual std::shared_ptr<I_VertexBuffer> CreateVertexBuffer(std::span<const f32> data, const BufferLayout& layout) = 0;

	/**
	 * @brief Allocates a texture: a render target, or an image filled from the descriptor's initial data
	 * @details Shared like the other resources: a texture outlives the pass that writes it and the one that reads it,
	 *			and the renderer's scene target is held across frames. Throws std::runtime_error when the descriptor
	 *			cannot be honoured - a zero size, or initial data that does not fill the texture exactly
	 */
	[[nodiscard]] virtual std::shared_ptr<I_Texture> CreateTexture(const TextureDescriptor& descriptor) = 0;

	/**
	 * @brief Creates an immutable sampler state
	 * @details Created once, at load time, and bound as often as needed: every backend builds the native object up
	 *			front, so there is nothing to gain from creating one per draw and a driver call to lose
	 */
	[[nodiscard]] virtual std::shared_ptr<I_Sampler> CreateSampler(const SamplerDescriptor& descriptor) = 0;

public:
	/**
	 * @brief Opens a render pass
	 * @param descriptor The targets, load and store actions
	 * @return std::unique_ptr<I_CommandEncoder> The encoder that records the pass
	 */
	[[nodiscard]] virtual std::unique_ptr<I_CommandEncoder> BeginRenderPass(const RenderPassDescriptor& descriptor) = 0;

public:
	/**
	 * @brief The queue textures are uploaded through without waiting for the copy
	 * @return I_UploadQueue& The device's queue: owned by the device, alive as long as it is
	 * @details A reference, not a factory: one queue per device, so every upload lands on the same timeline and one
	 *			Submit per frame sends them all
	 */
	[[nodiscard]] virtual I_UploadQueue& GetUploadQueue() = 0;

	/**
	 * @brief The cache CreatePipelineState takes compiled pipelines from, and adds the new ones to
	 * @return I_PipelineCache& The device's cache: owned by the device, alive as long as it is
	 * @details Asked for only to save it or to read its counts: the pipelines go through it on their own
	 */
	[[nodiscard]] virtual I_PipelineCache& GetPipelineCache() = 0;

public:
	/**
	 * @brief Which graphics API this device belongs to
	 * @return Types::GraphicsApi Its backend
	 */
	[[nodiscard]] virtual Types::GraphicsApi GetGraphicApi() = 0;

	/**
	 * @brief Gets the depth range this backend's clip space maps onto
	 * @details Backends disagree on it, and a projection matrix built for the wrong one puts half the scene behind
	 *			the near plane. It is asked of the device rather than derived from the API by whoever needs it: the
	 *			device is the one object that always knows, and a camera has no business naming a backend
	 */
	[[nodiscard]] virtual Types::ClipConvention GetClipConvention() const = 0;

	/**
	 * @brief Whether a texture of a format can be created and sampled on this device
	 * @param format The format to ask about
	 * @return bool False for a format the backend has no name for, and for one this GPU or driver lacks
	 * @details Asked before a format is chosen, not after a creation fails: an image that can reach the GPU in several
	 *			formats takes the best one the device says yes to. The answer depends on the device, not on the API -
	 *			OpenGL has BC7 from 4.2, but the 4.1 of macOS lacks it, while Metal on the same Mac has it
	 */
	[[nodiscard]] virtual bool SupportsTextureFormat(Types::PixelFormat format) const = 0;
};

template <Types::GraphicsApi Api>
class I_GraphicDeviceBase: public I_GraphicDevice {
public:
	/**
	 * @brief Which graphics API this device belongs to: the one the class was instantiated for
	 * @return Types::GraphicsApi Api
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() override { return Api; }
};

}

#endif //CE_RHI_DEVICE_I_GRAPHICDEVICE_HPP
