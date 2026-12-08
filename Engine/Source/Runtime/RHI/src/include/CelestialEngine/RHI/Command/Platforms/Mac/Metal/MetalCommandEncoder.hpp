//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Command/Platforms/Mac/Metal
// File: MetalCommandEncoder.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-04
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#pragma once

#ifndef CE_RHI_COMMAND_METALCOMMANDENCODER_HPP
#define CE_RHI_COMMAND_METALCOMMANDENCODER_HPP

#include "CelestialEngine/RHI/Command/I_CommandEncoder.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <Foundation/Foundation.hpp>


namespace MTL {
class Buffer;
class CommandBuffer;
class CommandQueue;
class RenderCommandEncoder;
class RenderPassDescriptor;
}

namespace CE::RHI {

class MetalGraphicDevice;

/**
 * @class MetalCommandEncoder
 * @brief One render pass, recorded into an MTL::CommandBuffer and committed when the pass ends
 * @details Where the OpenGL encoder pretends to record and actually issues, this one really does record: every call
 *			lands in a command buffer that the GPU only sees at End(). That is the model I_CommandEncoder was shaped
 *			for, and the reason the interface has an End() at all.
 *
 *			One command buffer per frame, not per pass: the device opens it and every encoder of the frame writes into
 *			it. That is what makes Metal order a pass that loads an attachment after the pass that wrote it - a
 *			guarantee that holds within a command buffer and not between two of them. The swapchain commits it once,
 *			together with the present, after the last pass has closed.
 *
 *			It owns the command buffer and the encoder, and nothing that is drawn: the resources passed to the setters
 *			are borrowed until the pass ends, the same contract a Vulkan command buffer carries
 */
class CE_RHI_API MetalCommandEncoder final: public I_CommandEncoderBase<Types::GraphicsApi::Metal> {
public:
	/**
	 * @brief Starts encoding the pass described by the descriptor into the frame's command buffer
	 * @param graphicDevice The device whose ring the constants of this pass are copied into; it opened the pass, so it
	 *			outlives it
	 * @param nativeCommandBuffer The frame's command buffer, shared with every other pass of the same frame
	 * @param nativePassDescriptor The already built MTL render pass descriptor - attachments, load and store actions
	 * @details Throws std::runtime_error when the queue hands back no command buffer, or when the descriptor is one
	 *			Metal will not encode against; both are fatal for the frame, not skippable
	 */
	MetalCommandEncoder(MetalGraphicDevice& graphicDevice, MTL::CommandBuffer* nativeCommandBuffer, const MTL::RenderPassDescriptor* nativePassDescriptor);

	MetalCommandEncoder(const MetalCommandEncoder&) = delete;
	MetalCommandEncoder(MetalCommandEncoder&&) noexcept = default;

	/**
	 * @brief Ends the encoding if End was not called
	 */
	~MetalCommandEncoder() override;

public:
	MetalCommandEncoder& operator = (const MetalCommandEncoder&) = delete;
	MetalCommandEncoder& operator = (MetalCommandEncoder&&) noexcept = default;

public:
	/**
	 * @brief Encodes one indexed draw with the current pipeline, vertex buffer and index buffer
	 */
	void DrawIndexed(u32 indexCount, u32 firstIndex, u32 baseVertex) override;

	/**
	 * @brief Ends the pass and commits its command buffer to the GPU
	 * @details Closes the encoder and nothing else. The command buffer is the frame's, not this pass', and the
	 *			swapchain commits it once - with the present - after the last pass has closed
	 */
	void End() override;

public:
	/**
	 * @brief Sets the compiled pipeline, its depth state, and the rasterizer state Metal keeps on the encoder
	 * @details Three calls, not one: cull mode and winding are encoder state in Metal, so they are read back out of
	 *			the pipeline's descriptor here. Setting them every time a pipeline is bound is what keeps a pass from
	 *			inheriting the previous pipeline's culling
	 */
	void SetPipelineState(const I_PipelineState& pipelineState) override;

	/**
	 * @brief Remembers the index buffer, which Metal takes at draw time rather than as a binding
	 */
	void SetIndexBuffer(const I_IndexBuffer& indexBuffer) override;

	/**
	 * @brief Remembers the index buffer, which Metal takes at draw time rather than as a binding
	 */
	void SetVertexBuffer(const I_VertexBuffer& vertexBuffer) override;

	/**
	 * @brief Sets the viewport rectangle and the depth range
	 */
	void SetViewport(const Viewport& viewport) override;

	/**
	 * @brief Sets the fragment texture at index slot
	 * @param slot The engine's texture slot
	 * @param texture The texture, which must be a Metal one
	 */
	void SetFragmentTexture(u32 slot, const I_Texture& texture) override;

	/**
	 * @brief Sets the fragment sampler at index slot
	 * @param slot The engine's sampler slot
	 * @param sampler The sampler, which must be a Metal one
	 */
	void SetFragmentSampler(u32 slot, const I_Sampler& sampler) override;

	/**
	 * @brief Copies constants for the vertex stage into the encoder, at buffer index slot
	 * @param slot The engine's binding
	 * @param data The bytes, laid out as the shader's struct
	 */
	void SetVertexConstants(u32 slot, std::span<const std::byte> data) override;

	/**
	 * @brief Copies constants for the fragment stage into the encoder, at buffer index slot
	 * @param slot The engine's binding
	 * @param data The bytes, laid out as the shader's struct
	 */
	void SetFragmentConstants(u32 slot, std::span<const std::byte> data) override;

private:
	/// Borrowed; owns the ring SetVertexConstants and SetFragmentConstants copy into
	MetalGraphicDevice* _graphicDevice = nullptr;

	/// Borrowed, and shared with every other pass of this frame: the device owns it and the swapchain commits it
	MTL::CommandBuffer* _nativeCommandBuffer = nullptr;
	NS::SharedPtr<MTL::RenderCommandEncoder> _nativeCommandEncoder;

	/// Taken from the pipeline: Metal wants the primitive type as an argument of the draw call, as OpenGL does
	Types::PrimitiveTopology _topology = Types::PrimitiveTopology::None;
	bool _ended = false;

	MTL::Buffer* _nativeIndexBuffer = nullptr; ///< Borrowed; owned by the MetalIndexBuffer the caller keeps alive
	std::size_t _indexCount = 0; ///< Indices in that buffer, to bounds-check the draws in Debug
};

}

#endif //CE_RHI_COMMAND_METALCOMMANDENCODER_HPP
