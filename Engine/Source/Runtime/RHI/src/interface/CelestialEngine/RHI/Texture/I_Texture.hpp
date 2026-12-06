//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Swapchain
// File: I_Texture.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_RHI_TEXTURE_I_TEXTURE_HPP
#define CE_RHI_TEXTURE_I_TEXTURE_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <algorithm>
#include <bit>
#include <span>
#include <utility>
#include <string_view>


namespace CE::RHI {

/**
 * @brief The number of levels of a complete mip chain: the full size, then halved until 1x1
 * @details Each level halves both sides, rounding down and never below 1, so the longest side decides how many there
 *			are: floor(log2(max(width, height))) + 1, which is the bit width of that side. 1024x1024 has 11 levels, a
 *			1x1 texture has 1, and a zero-sized one has none
 */
[[nodiscard]] constexpr u32 GetFullMipLevelCount(const u32 width, const u32 height) {
	return static_cast<u32>(std::bit_width(std::max(width, height)));
}

/**
 * @struct TextureDescriptor
 * @brief Everything a texture has to be told before it is allocated
 * @details Deliberately short. There is no array length and no sampler here: a field invented ahead of its first use
 *			is a guess that every backend then has to honour. The mip count is here because images sampled smaller
 *			than they are need it
 */
struct CE_RHI_API TextureDescriptor {
	u32 width = 0;
	u32 height = 0;

	/// 1 for a texture that is only its full-size image. More than 1 asks for a mip chain the GPU builds from the
	/// initial data at creation, so it needs initial data; GetFullMipLevelCount(width, height) is the whole chain
	u32 mipLevelCount = 1;

	Types::PixelFormat format = Types::PixelFormat::RGBA8Unorm;
	/// Both flags by default: a render target nobody can read is only useful as a depth buffer, and that case says so
	Types::TextureUsage usage = Types::TextureUsage::RenderTarget | Types::TextureUsage::ShaderRead;

	/// Borrowed for the duration of the call only - it becomes the object's label in a GPU capture
	std::string_view debugName;

	/// The texels the texture starts with: rows top to bottom, tightly packed, width * GetBytesPerPixel(format) bytes
	/// each. Empty for a texture the GPU fills - a render target. Borrowed for the duration of the call only: the
	/// backend has copied it by the time CreateTexture returns
	std::span<const std::byte> initialData{};

	/**
	 * @brief True when there is no initial data, or exactly enough of it for the whole texture - nothing in between
	 */
	[[nodiscard]] bool IsEmptyOrValidInitialData() const {
		return initialData.empty() or initialData.size() == static_cast<size_t>(width) * height * Types::GetBytesPerPixel(format);
	}

	/**
	* @brief True for at least one level and at most a full chain, and for a chain only with the image it is built from
	*/
	[[nodiscard]] bool IsValidMipLevelCount() const {
		return mipLevelCount >= 1 and mipLevelCount <= GetFullMipLevelCount(width, height) and (mipLevelCount == 1 or not initialData.empty());
	}
};

/**
 * @class I_Texture
 * @brief An image the GPU owns: a render target, and later anything sampled
 * @details The type RenderPassDescriptor has been pointing at since it was written. It carries no way to get at the
 *			native object, on purpose: a backend casts to its own concrete class after checking GetGraphicApi, the
 *			same contract the pipelines and the buffers already follow.
 *
 *			Immutable once created. Every API allows the contents to change and none allows the size or the format to,
 *			so a resize is a new texture and whoever held the old one has a stale pointer - which is exactly what
 *			I_Swapchain::Resize already warns about
 */
class I_Texture {
public:
	virtual ~I_Texture() = default;

public:
	/**
	 * @brief The width
	 * @return u32 The width of mip level 0, in pixels
	 */
	[[nodiscard]] virtual u32 GetWidth() const = 0;
	/**
	 * @brief The height
	 * @return u32 The height of mip level 0, in pixels
	 */
	[[nodiscard]] virtual u32 GetHeight() const = 0;
	/**
	 * @brief The size
	 * @return std::pair<u32, u32> Width and height of mip level 0, in pixels
	 */
	[[nodiscard]] virtual std::pair<u32, u32> GetSize() const = 0;
	/**
	 * @brief The pixel format
	 * @return Types::PixelFormat The format
	 */
	[[nodiscard]] virtual Types::PixelFormat GetFormat() const = 0;
	/**
	 * @brief What the texture can be used for
	 * @return Types::TextureUsage The usage flags
	 */
	[[nodiscard]] virtual Types::TextureUsage GetUsage() const = 0;
	/**
	 * @brief How many mip levels the texture has
	 * @return u32 The level count
	 */
	[[nodiscard]] virtual u32 GetMipLevelCount() const = 0;

	/**
	 * @brief Which graphics API this texture belongs to
	 * @return Types::GraphicsApi Its backend
	 */
	[[nodiscard]] virtual Types::GraphicsApi GetGraphicApi() const = 0;
};

template <Types::GraphicsApi Api>
class I_TextureBase: public I_Texture {
public:
	/**
	 * @brief Which graphics API this texture belongs to: the one the class was instantiated for
	 * @return Types::GraphicsApi Api
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return Api; }
};

}

#endif //CE_RHI_TEXTURE_I_TEXTURE_HPP
