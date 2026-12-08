//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Buffer/Platforms/Common/OpenGl
// File: OpenGlBuffer.hpp
// Created by: Catalin Chirosca
// Created: 2026-07-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#pragma once

#ifndef CE_RHI_BUFFER_OPENGLBUFFER_HPP
#define CE_RHI_BUFFER_OPENGLBUFFER_HPP

#include "CelestialEngine/RHI/Buffer/I_Buffer.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"


namespace CE::RHI {

/**
 * @brief Turns a byte offset into the pointer argument glVertexAttribPointer reads it from
 * @param offset The offset, in bytes
 * @return const void* The offset as a pointer
 */
CE_RHI_API const void* OpenGlBufferOffset(u32 offset);

#pragma region OpenGlVertexBuffer
/**
 * @class OpenGlVertexBuffer
 * @brief OpenGL implementation of a vertex buffer object (VBO)
 * @details Owns an OpenGL buffer object created on construction and deleted on destruction; Bind/Unbind
 *			attach/detach it to GL_ARRAY_BUFFER
 */
class CE_RHI_API OpenGlVertexBuffer final: public I_VertexBufferBase<Types::GraphicsApi::OpenGL> {
public:
	/**
	 * @brief Creates the buffer and uploads the vertices, with an empty layout
	 * @param vertices The vertex data
	 * @param count How many floats it holds
	 */
	OpenGlVertexBuffer(const f32* vertices, std::size_t count);

	/**
	 * @brief Creates the buffer and uploads the vertices
	 * @param vertices The vertex data
	 * @param count How many floats it holds
	 * @param layout How the attributes are laid out
	 */
	OpenGlVertexBuffer(const f32* vertices, std::size_t count, const BufferLayout& layout);
	/**
	 * @brief Creates the buffer and uploads the vertices, taking the layout over
	 * @param vertices The vertex data
	 * @param count How many floats it holds
	 * @param layout How the attributes are laid out
	 */
	OpenGlVertexBuffer(const f32* vertices, std::size_t count, BufferLayout&& layout);

	OpenGlVertexBuffer() = default;
	OpenGlVertexBuffer(const OpenGlVertexBuffer&) = delete;
	/**
	 * @brief Takes the GL buffer over; the moved-from one holds none
	 * @param other The OpenGlVertexBuffer to move from
	 */
	OpenGlVertexBuffer(OpenGlVertexBuffer&& other) noexcept;

	/**
	 * @brief Deletes the GL buffer
	 */
	~OpenGlVertexBuffer() override;

public:
	OpenGlVertexBuffer& operator = (const OpenGlVertexBuffer&) = delete;
	/**
	 * @brief Releases the GL buffer this one holds, then takes the other's over
	 * @param other The OpenGlVertexBuffer to move from
	 * @return OpenGlVertexBuffer& This OpenGlVertexBuffer
	 */
	OpenGlVertexBuffer& operator = (OpenGlVertexBuffer&& other) noexcept;

public:
	/**
	 * @brief Binds the buffer to GL_ARRAY_BUFFER
	 */
	void BindBuffer() const;
	/**
	 * @brief Unbinds GL_ARRAY_BUFFER
	 */
	void UnbindBuffer() const;
	/**
	 * @brief Binds the buffer and points the vertex attributes at its layout
	 * @param firstAttributeIndex The first attribute index the layout's elements take
	 * @return u32 The next free attribute index
	 */
	[[nodiscard]] u32 BindLayout(u32 firstAttributeIndex) const override;

	/**
	 * @brief Sets how the vertices are laid out
	 * @param layout The layout
	 */
	void SetLayout(const BufferLayout& layout) override;
	/**
	 * @brief Sets how the vertices are laid out, taking the layout over
	 * @param layout The layout
	 */
	void SetLayout(BufferLayout&& layout) override;
	/**
	 * @brief How the vertices are laid out
	 * @return const BufferLayout& The layout
	 */
	[[nodiscard]] const BufferLayout& GetLayout() const override { return _vertexBufferLayout; }

private:
	BufferLayout _vertexBufferLayout;
	u32 _renderID = 0;
};
#pragma endregion

#pragma region OpenGlIndexBuffer
class CE_RHI_API OpenGlIndexBuffer final: public I_IndexBufferBase<Types::GraphicsApi::OpenGL> {
public:
	/**
	 * @brief Creates the buffer and uploads the indices
	 * @param indices The index data
	 * @param count How many indices it holds
	 */
	OpenGlIndexBuffer(const u32* indices, std::size_t count);

	OpenGlIndexBuffer() = default;
	OpenGlIndexBuffer(const OpenGlIndexBuffer&) = delete;
	/**
	 * @brief Takes the GL buffer over; the moved-from one holds none
	 * @param other The OpenGlIndexBuffer to move from
	 */
	OpenGlIndexBuffer(OpenGlIndexBuffer&& other) noexcept;

	/**
	 * @brief Deletes the GL buffer
	 */
	~OpenGlIndexBuffer() override;

public:
	OpenGlIndexBuffer& operator = (const OpenGlIndexBuffer&) = delete;
	/**
	 * @brief Releases the GL buffer this one holds, then takes the other's over
	 * @param other The OpenGlIndexBuffer to move from
	 * @return OpenGlIndexBuffer& This OpenGlIndexBuffer
	 */
	OpenGlIndexBuffer& operator = (OpenGlIndexBuffer&& other) noexcept;

public:
	/**
	 * @brief Binds the buffer to GL_ELEMENT_ARRAY_BUFFER
	 */
	void BindBuffer() const;
	/**
	 * @brief Unbinds GL_ELEMENT_ARRAY_BUFFER
	 */
	void UnbindBuffer() const;
	/**
	 * @brief How many indices the buffer holds
	 * @return std::size_t The index count
	 */
	[[nodiscard]] std::size_t GetCount() const override { return _count; }

private:
	u32 _renderID = 0;
	std::size_t _count = 0;
};
#pragma endregion

}

#endif //CE_RHI_BUFFER_OPENGLBUFFER_HPP
