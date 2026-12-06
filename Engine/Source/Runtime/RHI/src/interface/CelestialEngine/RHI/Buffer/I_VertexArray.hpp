//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Buffer
// File: I_VertexArray.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-28
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_RHI_BUFFER_I_VERTEXARRAY_HPP
#define CE_RHI_BUFFER_I_VERTEXARRAY_HPP

#include "CelestialEngine/Types/Var/Vars.hpp"

#include <memory>


namespace CE::RHI {

class I_IndexBuffer;
class I_VertexBuffer;

class I_VertexArray {
public:
	virtual ~I_VertexArray() = default;

public:
	/**
	 * @brief The backend's name for the vertex array
	 * @return u32 Its id
	 */
	[[nodiscard]] virtual u32 GetRenderID() const = 0;

public:
	/**
	 * @brief A vertex array holds exactly one element buffer, so this replaces the previous one rather than adding to
	 *			it
	 */
	virtual void SetIndexBuffer(const std::shared_ptr<I_IndexBuffer>& indexBuffer) = 0;
	/**
	 * @brief Sets the index buffer, taking the pointer over: replaces the previous one
	 * @param indexBuffer The index buffer
	 */
	virtual void SetIndexBuffer(std::shared_ptr<I_IndexBuffer>&& indexBuffer) = 0;

	/**
	 * @brief Vertex buffers accumulate: each one contributes its own attributes to the same vertices, starting after
	 *			the slots the previously added buffers took. They describe one mesh together, they are not one mesh each
	 */
	virtual void AddVertexBuffer(const std::shared_ptr<I_VertexBuffer>& vertexBuffer) = 0;
	/**
	 * @brief Adds a vertex buffer, taking the pointer over: its attributes follow the previous buffers'
	 * @param vertexBuffer The vertex buffer
	 */
	virtual void AddVertexBuffer(std::shared_ptr<I_VertexBuffer>&& vertexBuffer) = 0;
	/**
	 * @brief Adds several vertex buffers, in order
	 * @param vertexBuffers The vertex buffers
	 */
	virtual void AddVertexBuffers(const std::initializer_list<std::shared_ptr<I_VertexBuffer>>& vertexBuffers) = 0;
};

}

#endif //CE_RHI_BUFFER_I_VERTEXARRAY_HPP
