//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Buffer
// File: I_Buffer.hpp
// Created by: Catalin Chirosca
// Created: 2026-07-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#pragma once

#ifndef CE_RHI_BUFFER_I_BUFFER_HPP
#define CE_RHI_BUFFER_I_BUFFER_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <string_view>
#include <vector>


namespace CE::RHI {

struct CE_RHI_API BufferElement {
	/**
	 * @brief Describes one attribute: its size and component count come from its type
	 * @param type The attribute's data type
	 * @param name Its name in the shader
	 * @param normalized Whether integer data is normalised to [0, 1] when read
	 */
	BufferElement(const Types::ShaderDataType type, const char* name, const bool normalized = false):
		type(type), normalized(normalized), size(Types::ShaderDataTypeSize(type)), componentCount(Types::ShaderDataTypeComponentCount(type)), name(name) {}

	Types::ShaderDataType type = Types::ShaderDataType::None;
	bool normalized = false;
	u32 size = 0;
	u32 offset = 0;
	u32 componentCount = 0;
	std::string_view name;
};

class BufferLayout {
public:
	BufferLayout() = default;

	/**
	 * @brief Builds a layout from its elements, in order, and works out each one's offset and the stride
	 * @param elements The attributes of one vertex
	 */
	BufferLayout(const std::initializer_list<BufferElement>& elements);

public:
	/**
	 * @brief The attributes, in order
	 * @return const std::vector<BufferElement>& The elements
	 */
	[[nodiscard]] const std::vector<BufferElement>& GetElements() const { return _elements; }
	/**
	 * @brief The size of one vertex
	 * @return u32 The stride, in bytes
	 */
	[[nodiscard]] u32 GetStride() const { return _stride; }

public:
	/**
	 * @brief The first element, for range-for
	 * @return std::vector<BufferElement>::iterator The first element
	 */
	std::vector<BufferElement>::iterator begin() { return _elements.begin(); }
	/**
	 * @brief Past the last element, for range-for
	 * @return std::vector<BufferElement>::iterator The end
	 */
	std::vector<BufferElement>::iterator end() { return _elements.end(); }

	/**
	 * @brief The first element, for range-for on a const layout
	 * @return std::vector<BufferElement>::const_iterator The first element
	 * @details A layout is read-only once built, so the const overloads are what the render path actually uses
	 */
	[[nodiscard]] std::vector<BufferElement>::const_iterator begin() const { return _elements.begin(); }
	/**
	 * @brief Past the last element, for range-for on a const layout
	 * @return std::vector<BufferElement>::const_iterator The end
	 */
	[[nodiscard]] std::vector<BufferElement>::const_iterator end() const { return _elements.end(); }

private:
	/**
	 * @brief Gives each element the offset after the previous ones and sums them into the stride
	 */
	void _CalculateOffsetsAndStride();

private:
	std::vector<BufferElement> _elements;
	u32 _stride = 0;
};

class I_VertexBuffer {
public:
	virtual ~I_VertexBuffer() = default;
public:
	/**
	 * @brief Sets how the vertices are laid out
	 * @param layout The layout
	 */
	virtual void SetLayout(const BufferLayout& layout) = 0;
	/**
	 * @brief Sets how the vertices are laid out, taking the layout over
	 * @param layout The layout
	 */
	virtual void SetLayout(BufferLayout&& layout) = 0;

public:
	/**
	 * @brief How the vertices are laid out
	 * @return const BufferLayout& The layout
	 */
	[[nodiscard]] virtual const BufferLayout& GetLayout() const = 0;
	/**
	 * @brief Which graphics API this vertex buffer belongs to
	 * @return Types::GraphicsApi Its backend
	 */
	[[nodiscard]] virtual Types::GraphicsApi GetGraphicApi() const = 0;

public:
	/**
	 * @brief Records this buffer's attribute layout into the currently bound vertex array
	 * @param firstAttributeIndex The first attribute slot to use, so several buffers can share one vertex array
	 * @return The number of attribute slots consumed, i.e. the first free slot after this buffer
	 */
	[[nodiscard]] virtual u32 BindLayout(u32 firstAttributeIndex) const = 0;
};

template <Types::GraphicsApi Api>
class I_VertexBufferBase: public I_VertexBuffer {
public:
	/**
	 * @brief Which graphics API this vertex buffer belongs to: the one the class was instantiated for
	 * @return Types::GraphicsApi Api
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return Api; }
};

class I_IndexBuffer {
public:
	virtual ~I_IndexBuffer() = default;
public:
	/**
	 * @brief How many indices the buffer holds
	 * @return std::size_t The index count
	 */
	[[nodiscard]] virtual std::size_t GetCount() const = 0;
	/**
	 * @brief Which graphics API this index buffer belongs to
	 * @return Types::GraphicsApi Its backend
	 */
	[[nodiscard]] virtual Types::GraphicsApi GetGraphicApi() const = 0;
};

template <Types::GraphicsApi Api>
class I_IndexBufferBase: public I_IndexBuffer {
public:
	/**
	 * @brief Which graphics API this index buffer belongs to: the one the class was instantiated for
	 * @return Types::GraphicsApi Api
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return Api; }
};

}

#endif //CE_RHI_BUFFER_I_BUFFER_HPP
