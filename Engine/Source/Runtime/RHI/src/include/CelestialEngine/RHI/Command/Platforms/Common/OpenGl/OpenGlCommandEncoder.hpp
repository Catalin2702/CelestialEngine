//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Command/Platforms/Common/OpenGl
// File: OpenGlCommandEncoder.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-30
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#pragma once

#ifndef CE_RHI_COMMAND_OPENGLCOMMANDENCODER_HPP
#define CE_RHI_COMMAND_OPENGLCOMMANDENCODER_HPP

#include "CelestialEngine/RHI/Buffer/Platforms/Common/OpenGl/OpenGlBuffer.hpp"
#include "CelestialEngine/RHI/Command/I_CommandEncoder.hpp"
#include "CelestialEngine/RHI/Command/Viewport.hpp"
#include "CelestialEngine/RHI/Pipeline/Platforms/Common/OpenGl/OpenGlPipelineState.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"

#include <span>

namespace CE::RHI {

/**
 * @brief Converts a viewport stated top-left into the bottom-left convention OpenGL measures from
 * @param viewport The rectangle as the caller stated it, y growing downwards from the top of the target
 * @param targetHeight Full height of the render target, in pixels; what the top edge is measured against
 * @return Viewport The same rectangle with y measured from the bottom instead; everything else untouched
 * @details OpenGL is the one backend whose window origin is the bottom-left corner, so the conversion lives with it
 *			rather than in the Viewport every backend shares. Only y moves - a flipped width or height would be a
 *			different rectangle, not a different origin - and the depth range is never touched, being no part of the
 *			target's pixels.
 *
 *			A free function, and pure: it is the one rule this encoder carries that can be checked without a context
 */
[[nodiscard]] CE_RHI_API Viewport ToOpenGlViewport(const Viewport& viewport, u32 targetHeight);

/**
 * @class OpenGlCommandEncoder
 * @brief Records one render pass' worth of OpenGL calls
 * @details OpenGL has no command buffer, so nothing is actually recorded: every method issues its GL call straight
 *			away and the driver holds the state. The class exists so the renderer can be written once against
 *			I_CommandEncoder and still run on the backends that do have command buffers.
 *
 *			It owns exactly one thing, a vertex array. That is a GL wart, not a design choice: before GL 4.3 the
 *			attribute format and the buffers it reads from live together in a VAO, and macOS caps at 4.1, so binding a
 *			vertex buffer on its own would record nothing. The other backends need no such object - the format lives in
 *			the pipeline there - which is why it stays here rather than in I_CommandEncoder.
 *
 *			It owns nothing else: the resources handed to the setters are borrowed for the duration of the call, and
 *			the caller must keep them alive until the pass ends, exactly as a DX12 command list or a Vulkan command
 *			buffer requires
 */
class OpenGlCommandEncoder final: public I_CommandEncoderBase<Types::GraphicsApi::OpenGL> {
public:
	/**
	 * @brief Creates and binds the encoder's vertex array, and sets the pass' default viewport
	 * @param width Width of the render area, in target pixels
	 * @param height Height of the render area, in target pixels
	 * @param uniformBuffers Send the constants to the shader
	 * @details The viewport starts covering the whole render area, the way a Metal render command encoder does.
	 *			Without that, glViewport - which is global and survives the pass that set it - would silently hand the
	 *			next pass whatever rectangle the previous one left behind
	 */
	OpenGlCommandEncoder(u32 width, u32 height, std::span<const u32> uniformBuffers);

	OpenGlCommandEncoder(const OpenGlCommandEncoder&) = delete;
	/**
	 * @brief Takes the pass over; the moved-from one holds none
	 * @param other The OpenGlCommandEncoder to move from
	 */
	OpenGlCommandEncoder(OpenGlCommandEncoder&& other) noexcept;

	/**
	 * @brief Ends the pass if End was not called
	 */
	~OpenGlCommandEncoder() override;

public:
	OpenGlCommandEncoder& operator = (const OpenGlCommandEncoder&) = delete;
	/**
	 * @brief Ends the pass this one holds, if still open, then takes the other's over
	 * @param other The OpenGlCommandEncoder to move from
	 * @return OpenGlCommandEncoder& This OpenGlCommandEncoder
	 */
	OpenGlCommandEncoder& operator = (OpenGlCommandEncoder&& other) noexcept;

public:
	/**
	 * @brief Makes the pipeline's program and fixed-function state current, and adopts its topology
	 */
	void SetPipelineState(const I_PipelineState& pipelineState) override;

	/**
	 * @brief Binds the element buffer into the encoder's vertex array
	 */
	void SetIndexBuffer(const I_IndexBuffer& indexBuffer) override;

	/**
	 * @brief Binds the vertex buffer and records its attribute layout into the encoder's vertex array
	 * @details The attributes always start at slot 0, so a second call replaces the first rather than adding to it:
	 *			one vertex buffer per draw. Feeding a draw from several buffers needs the binding slot that
	 *			IASetVertexBuffers and vkCmdBindVertexBuffers take and I_CommandEncoder does not expose yet
	 */
	void SetVertexBuffer(const I_VertexBuffer& vertexBuffer) override;

	/**
	 * @brief Sets the viewport rectangle and the depth range, flipping the origin on the way in
	 * @details The caller states the rectangle top-left, so it has to be turned round against the height of the
	 *			target - which the encoder was given when the pass opened, and the caller need never repeat
	 */
	void SetViewport(const Viewport& viewport) override;

	/**
	 * @brief Binds the texture to texture unit slot
	 * @param slot The engine's texture slot
	 * @param texture The texture, which must be an OpenGL one
	 */
	void SetFragmentTexture(u32 slot, const I_Texture& texture) override;

	/**
	 * @brief Binds the sampler object to texture unit `slot`, overriding the bound texture's own parameters
	 * @details Remembered so End() can unbind it: a sampler left on a unit would silently re-filter whatever the next
	 *			pass - or the ImGui backend - binds there
	 */
	void SetFragmentSampler(u32 slot, const I_Sampler& sampler) override;

	/**
	 * @brief Uploads constants for the vertex stage to the uniform block at slot
	 * @param slot The engine's binding
	 * @param data The bytes to upload, laid out as the block (std140)
	 */
	void SetVertexConstants(u32 slot, std::span<const std::byte> data) override;

	/**
	 * @brief Uploads constants for the fragment stage to the uniform block at slot
	 * @param slot The engine's binding
	 * @param data The bytes to upload, laid out as the block (std140)
	 */
	void SetFragmentConstants(u32 slot, std::span<const std::byte> data) override;

public:
	/**
	 * @brief Draws indexed geometry with the currently bound pipeline, vertex array and element buffer
	 * @param indexCount How many indices to read
	 * @param firstIndex Index to start reading at, as an offset into the element buffer
	 * @param baseVertex Value added to every index before it is used to fetch a vertex
	 */
	void DrawIndexed(u32 indexCount, u32 firstIndex, u32 baseVertex) override;

	/**
	 * @brief Ends the pass, leaving the global GL state as it was found
	 */
	void End() override;

private:
	/**
	 * @brief Uploads bytes into the encoder's uniform buffer and binds it to a uniform block binding
	 * @param binding The uniform block binding
	 * @param data The bytes to upload
	 */
	void _UploadConstants(u32 binding, std::span<const std::byte> data) const;

private:
	/// Taken from the pipeline, not from the draw call: OpenGL wants the primitive mode as an argument of glDraw*,
	/// while the other backends bake it into the pipeline object
	Types::PrimitiveTopology _topology = Types::PrimitiveTopology::None;
	bool _ended = false; ///< Guards against recording after End()

	u32 _vaoID = 0;   ///< The vertex array the attribute layout is recorded into

	/// Height of the render area the pass was opened on, kept to flip the origin of every viewport set on it
	u32 _targetHeight = 0;

	std::size_t _indexCount = 0; ///< Indices held by the bound element buffer, to bounds-check the draws in Debug

	u32 _boundSamplerSlots = 0; ///< One bit per texture unit a sampler was bound to, unbound again at End()

	std::span<const u32> _uniformBuffers;
};

}

#endif //CE_RHI_COMMAND_OPENGLCOMMANDENCODER_HPP
