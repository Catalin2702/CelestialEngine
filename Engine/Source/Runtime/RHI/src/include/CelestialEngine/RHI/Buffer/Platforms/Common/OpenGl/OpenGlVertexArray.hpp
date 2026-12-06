//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Buffer
// File: OpenGlVertexArray.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-28
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_RHI_BUFFER_OPENGLVERTEXARRAY_HPP
#define CE_RHI_BUFFER_OPENGLVERTEXARRAY_HPP

#include "CelestialEngine/RHI/Buffer/I_VertexArray.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"

#include <vector>


namespace CE::RHI {

class OpenGlIndexBuffer;
class OpenGlVertexBuffer;

class CE_RHI_API OpenGlVertexArray final: public I_VertexArray {
public:
	/**
	 * @brief Creates the GL vertex array object
	 */
	OpenGlVertexArray();

	OpenGlVertexArray(const OpenGlVertexArray&) = delete;
	/**
	 * @brief Takes the vertex array object over; the moved-from one holds none
	 * @param other The OpenGlVertexArray to move from
	 */
	OpenGlVertexArray(OpenGlVertexArray&& other) noexcept;

	/**
	 * @brief Deletes the vertex array object
	 */
	~OpenGlVertexArray() override;

public:
	OpenGlVertexArray& operator = (const OpenGlVertexArray&) = delete;
	/**
	 * @brief Releases the vertex array object this one holds, then takes the other's over
	 * @param other The OpenGlVertexArray to move from
	 * @return OpenGlVertexArray& This OpenGlVertexArray
	 */
	OpenGlVertexArray& operator = (OpenGlVertexArray&& other) noexcept;

public:
	/**
	 * @brief Binds the vertex array
	 */
	void Bind() const;
	/**
	 * @brief Unbinds the vertex array
	 */
	void Unbind() const;

	/**
	 * @brief The GL name of the vertex array
	 * @return u32 The vertex array object
	 */
	[[nodiscard]] u32 GetRenderID() const override { return _renderID; }

public:
	/**
	 * @brief Sets the index buffer, which must be an OpenGL one, and binds it to the array
	 * @param indexBuffer The index buffer
	 */
	void SetIndexBuffer(const std::shared_ptr<I_IndexBuffer>& indexBuffer) override;
	/**
	 * @brief Sets the index buffer, which must be an OpenGL one, and binds it to the array, taking the pointer over
	 * @param indexBuffer The index buffer
	 */
	void SetIndexBuffer(std::shared_ptr<I_IndexBuffer>&& indexBuffer) override;

	/**
	 * @brief Sets the index buffer and binds it to the array
	 * @param indexBuffer The index buffer
	 */
	void SetIndexBuffer(const std::shared_ptr<OpenGlIndexBuffer>& indexBuffer);
	/**
	 * @brief Sets the index buffer and binds it to the array, taking the pointer over
	 * @param indexBuffer The index buffer
	 */
	void SetIndexBuffer(std::shared_ptr<OpenGlIndexBuffer>&& indexBuffer);

	/**
	 * @brief Adds a vertex buffer, which must be an OpenGL one, and binds its layout after the previous ones
	 * @param vertexBuffer The vertex buffer
	 */
	void AddVertexBuffer(const std::shared_ptr<I_VertexBuffer>& vertexBuffer) override;
	/**
	 * @brief Adds a vertex buffer, which must be an OpenGL one, taking the pointer over
	 * @param vertexBuffer The vertex buffer
	 */
	void AddVertexBuffer(std::shared_ptr<I_VertexBuffer>&& vertexBuffer) override;
	/**
	 * @brief Adds several vertex buffers, which must be OpenGL ones, in order
	 * @param vertexBuffers The vertex buffers
	 */
	void AddVertexBuffers(const std::initializer_list<std::shared_ptr<I_VertexBuffer>>& vertexBuffers) override;

	/**
	 * @brief Adds a vertex buffer and binds its layout after the previous ones
	 * @param vertexBuffer The vertex buffer
	 */
	void AddVertexBuffer(const std::shared_ptr<OpenGlVertexBuffer>& vertexBuffer);
	/**
	 * @brief Adds a vertex buffer, taking the pointer over
	 * @param vertexBuffer The vertex buffer
	 */
	void AddVertexBuffer(std::shared_ptr<OpenGlVertexBuffer>&& vertexBuffer);
	/**
	 * @brief Adds several vertex buffers, in order
	 * @param vertexBuffers The vertex buffers
	 */
	void AddVertexBuffers(const std::initializer_list<std::shared_ptr<OpenGlVertexBuffer>>& vertexBuffers);

public:
	/**
	 * @brief The index buffer
	 * @return const std::shared_ptr<OpenGlIndexBuffer>& The index buffer; null when none was set
	 */
	[[nodiscard]] const std::shared_ptr<OpenGlIndexBuffer>& GetIndexBuffer() const { return _indexBuffer; }
	/**
	 * @brief The vertex buffers, in the order they were added
	 * @return const std::vector<std::shared_ptr<OpenGlVertexBuffer>>& The vertex buffers
	 */
	[[nodiscard]] const std::vector<std::shared_ptr<OpenGlVertexBuffer>>& GetVertexBuffers() const { return _vertexBuffers; }

private:
	/**
	 * @brief Attaches the element buffer to this vertex array; it must already be bound
	 */
	static void _AttachIndexBuffer(const std::shared_ptr<OpenGlIndexBuffer>& indexBuffer);
	/**
	 * @brief Records the buffer's attribute layout into this vertex array, after the slots already taken; it must
	 *			already be bound
	 */
	static void _AttachVertexBuffer(const std::shared_ptr<OpenGlVertexBuffer>& vertexBuffer, u32& attributeCount);

private:
	/// A vertex array has a single element buffer binding: setting a new one replaces whatever was bound before
	std::shared_ptr<OpenGlIndexBuffer> _indexBuffer;
	std::vector<std::shared_ptr<OpenGlVertexBuffer>> _vertexBuffers;

	/// First free attribute slot; each vertex buffer's layout starts where the previous one ended
	u32 _attributeCount = 0;
	u32 _renderID = 0;
};

}

#endif //CE_RHI_BUFFER_OPENGLVERTEXARRAY_HPP
