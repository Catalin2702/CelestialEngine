//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Command
// File: I_CommandEncoder.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-29
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_RHI_COMMAND_I_COMMANDENCODER_HPP
#define CE_RHI_COMMAND_I_COMMANDENCODER_HPP

#include "CelestialEngine/Types/Types.hpp"

#include <span>

namespace CE::RHI {

class I_IndexBuffer;
class I_VertexBuffer;

class I_PipelineState;

class I_Sampler;
class I_Texture;

struct Viewport;

class I_CommandEncoder {
public:
	virtual ~I_CommandEncoder() = default;

public:
	/**
	 * @brief Draws indexed geometry with the bound pipeline and buffers
	 * @param indexCount How many indices to read
	 * @param firstIndex Index to start reading at
	 * @param baseVertex Value added to every index before it fetches a vertex
	 */
	virtual void DrawIndexed(u32 indexCount, u32 firstIndex, u32 baseVertex) = 0;

	/**
	 * @brief Ends the pass: nothing may be recorded after it
	 */
	virtual void End() = 0;

public:
	/**
	 * @brief Binds the pipeline the next draws use
	 * @param pipelineState The pipeline
	 */
	virtual void SetPipelineState(const I_PipelineState& pipelineState) = 0;

	/**
	 * @brief Binds the index buffer the next draws read
	 * @param indexBuffer The index buffer
	 */
	virtual void SetIndexBuffer(const I_IndexBuffer& indexBuffer) = 0;

	/**
	 * @brief Binds the vertex buffer the next draws read
	 * @param vertexBuffer The vertex buffer
	 */
	virtual void SetVertexBuffer(const I_VertexBuffer& vertexBuffer) = 0;

	/**
	 * @brief Sets the viewport rectangle, top-left origin, and the depth range
	 * @param viewport The viewport
	 */
	virtual void SetViewport(const Viewport& viewport) = 0;

	/**
	 * @brief Binds a texture the fragment stage can read, at the given slot
	 * @param slot The binding of the shader's sampler2D - [[texture(slot)]] in MSL, texture unit `slot` in GL; below
	 *		  MAX_TEXTURE_SLOTS
	 * @param texture
	 * @details A shader that only fetches by pixel coordinate - the composite - needs nothing else. One that samples
	 *			at UV coordinates also needs SetFragmentSampler at the same slot
	 */
	virtual void SetFragmentTexture(u32 slot, const I_Texture& texture) = 0;

	/**
	 * @brief Binds the sampler a fragment shader reads the texture at the same slot with
	 * @param slot The binding of the shader's sampler2D - [[sampler(slot)]] in MSL, texture unit `slot` in GL; below
	 *		  MAX_TEXTURE_SLOTS
	 * @param sampler
	 */
	virtual void SetFragmentSampler(u32 slot, const I_Sampler& sampler) = 0;

	/**
	 * @brief Sets the constants the vertex stage reads at a binding
	 * @param slot The binding, from ShaderConstants.hpp
	 * @param data The bytes, laid out as the shader's block
	 */
	virtual void SetVertexConstants(u32 slot, std::span<const std::byte> data) = 0;

	/**
	 * @brief Sets the constants the fragment stage reads at a binding
	 * @param slot The binding, from ShaderConstants.hpp
	 * @param data The bytes, laid out as the shader's block
	 */
	virtual void SetFragmentConstants(u32 slot, std::span<const std::byte> data) = 0;

public:
	/**
	 * @brief Which graphics API this encoder belongs to
	 * @return Types::GraphicsApi Its backend
	 */
	[[nodiscard]] virtual Types::GraphicsApi GetGraphicApi() const = 0;
};

template <Types::GraphicsApi Api>
class I_CommandEncoderBase: public I_CommandEncoder {
public:
	/**
	 * @brief Which graphics API this encoder belongs to: the one the class was instantiated for
	 * @return Types::GraphicsApi Api
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return Api; }
};

}

#endif //CE_RHI_COMMAND_I_COMMANDENCODER_HPP
