//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Swapchain
// File: I_Texture.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-09
//

#pragma once

#ifndef CE_RHI_TEXTURE_I_TEXTURE_HPP
#define CE_RHI_TEXTURE_I_TEXTURE_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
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
 * @brief One side of a mip level: the full-size side halved once per level, rounded down, never below 1
 * @details 5 -> 2 -> 1 -> 1. A side of 0 stays 0, so a zero-sized texture keeps measuring zero bytes at every level.
 *			The shift is guarded because shifting a u32 by 32 or more is undefined behaviour, not 0
 */
[[nodiscard]] constexpr u32 GetMipLevelExtent(const u32 extent, const u32 level) {
	if (extent == 0)
		return 0;

	return level < 32u ? std::max(extent >> level, 1u) : 1u;
}

/**
 * @brief The bytes of one row of blocks of an image: what Metal calls bytesPerRow
 * @param width The image's width, in texels
 * @param format Its format
 * @return std::size_t The blocks across the image, rounded up, times the bytes of one. A 5 texels wide BC7 row is two
 *		   blocks, 32 bytes: the last block is only partly the image's, and is stored whole all the same
 */
[[nodiscard]] inline std::size_t GetRowByteSize(const u32 width, const Types::PixelFormat format) {
	const auto [blockWidth, _, blockByteSize] = Types::GetTexelBlock(format);
	return static_cast<std::size_t>((width + blockWidth -1 ) / blockWidth) * blockByteSize;
}

/**
 * @brief The bytes of a whole image: its rows of blocks, rounded up like the blocks across
 * @param width The image's width, in texels
 * @param height Its height, in texels
 * @param format Its format
 * @return std::size_t The image's size; width * height * GetBytesPerPixel for a plain format, whose blocks are 1x1
 */
[[nodiscard]] inline std::size_t GetImageByteSize(const u32 width, const u32 height, const Types::PixelFormat format) {
	const auto [blockWidth, blockHeight, blockByteSize] = Types::GetTexelBlock(format);
	return static_cast<std::size_t>((width + blockWidth - 1) / blockWidth) *
		static_cast<std::size_t>((height + blockHeight - 1) / blockHeight) *
		blockByteSize;
}

/**
 * @brief The bytes of the first levels of a mip chain, tightly packed one after the other
 * @param width The width of level 0
 * @param height The height of level 0
 * @param format The format of every level
 * @param levelCount How many levels, from level 0
 * @return std::size_t Their total size. With levelCount = n it is also where level n starts in data laid out level 0 first,
 *		   which is how the backends find each level inside TextureDescriptor::initialData
 */
[[nodiscard]] inline std::size_t GetMipChainByteSize(const u32 width, const u32 height, const Types::PixelFormat format, const u32 levelCount) {
	std::size_t size = 0;
	for (u32 level = 0; level < levelCount; ++level) {
		size += GetImageByteSize(GetMipLevelExtent(width, level), GetMipLevelExtent(height, level), format);
	}
	return size;
}

/**
 * @enum MipSource
 * @brief Where the levels below the full-size one come from, in a texture that has more than one
 */
enum class MipSource: u8 {
	Generate, ///< initialData is level 0 alone, and the GPU computes the others from it when the texture is created
	InitialData, ///< initialData is every level, level 0 first, each tightly packed right after the one above it
};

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

	/// 1 for a texture that is only its full-size image. More than 1 asks for a mip chain, which needs initial data:
	/// the levels themselves, or the image the GPU builds them from (mipSource). GetFullMipLevelCount(width, height)
	/// is the whole chain
	u32 mipLevelCount = 1;
	/// Read only when mipLevelCount > 1. Generate unless the levels were computed beforehand - a baked texture
	MipSource mipSource = MipSource::Generate;

	Types::PixelFormat format = Types::PixelFormat::RGBA8Unorm;
	/// Both flags by default: a render target nobody can read is only useful as a depth buffer, and that case says so
	Types::TextureUsage usage = Types::TextureUsage::RenderTarget | Types::TextureUsage::ShaderRead;

	/// Borrowed for the duration of the call only - it becomes the object's label in a GPU capture
	std::string_view debugName;

	/// The texels the texture starts with: rows of blocks top to bottom, tightly packed, GetRowByteSize(width, format)
	/// bytes each - level 0 alone, or every level one after the other (mipSource). Empty for a texture the GPU fills -
	/// a render target. Borrowed for the duration of the call only: the backend has copied it by the time CreateTexture returns
	std::span<const std::byte> initialData{};

	/**
	 * @brief How many levels the initial data holds when there is any: every level, or level 0 alone
	 */
	[[nodiscard]] u32 GetInitialDataLevelCount() const {
		return mipSource == MipSource::InitialData ? mipLevelCount : 1;
	}

	/**
	 * @brief True when there is no initial data, or exactly enough of it for the whole texture - nothing in between
	 */
	[[nodiscard]] bool IsEmptyOrValidInitialData() const {
		return initialData.empty() or initialData.size() == GetMipChainByteSize(width, height, format, GetInitialDataLevelCount());
	}

	/**
	 * @brief True when the backend has levels to compute itself: a chain whose levels the initial data does not bring
	 */
	[[nodiscard]] bool NeedsMipGeneration() const {
		return mipLevelCount > 1 and mipSource == MipSource::Generate;
	}

	/**
	* @brief True for at least one level and at most a full chain, and for a chain only with the image it is built from
	*/
	[[nodiscard]] bool IsValidMipLevelCount() const {
		return mipLevelCount >= 1 and mipLevelCount <= GetFullMipLevelCount(width, height) and (mipLevelCount == 1 or not initialData.empty());
	}

	/**
	 * @brief True for a plain format, and for a block-compressed one only when the texture asks nothing it cannot do
	 * @details Such a texture comes whole from whoever encoded it: it needs its data, every level of it, and nothing
	 *			may render into it. A GPU writes no blocks and computes no mips of one, on any backend
	 */
	[[nodiscard]] bool IsValidBlockCompressedUse() const {
		if (not Types::IsBlockCompressed(format))
			return true;

		return not initialData.empty() and not NeedsMipGeneration() and not Types::HasAnyFlags(usage, Types::TextureUsage::RenderTarget);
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
