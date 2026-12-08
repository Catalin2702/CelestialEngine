//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Texture
// File: BakedTexture.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#include "CelestialEngine/Core/Render/Texture/BakedTexture.hpp"
#include "CelestialEngine/RHI/Texture/I_Texture.hpp"
#include "CelestialEngine/Tools/Log/Log.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>


namespace CE::Core {

namespace {

// KTX 2.0 stores every number little-endian. So does every CPU the engine runs on, which lets a field be copied out
// of the file as it is; a big-endian port would have to swap the bytes here
static_assert(std::endian::native == std::endian::little, "BakedTexture reads KTX 2.0 fields as native integers");

/// The 12 bytes every KTX 2.0 file starts with: «KTX 20», then bytes that a text-mode transfer would have changed
constexpr std::array<u8, 12> Ktx2Identifier{0xAB, 0x4B, 0x54, 0x58, 0x20, 0x32, 0x30, 0xBB, 0x0D, 0x0A, 0x1A, 0x0A};

/// The identifier, nine u32 fields (format, sizes, counts, supercompression) and the index of the other blocks
constexpr std::size_t HeaderSize = 80;
/// One entry per level, right after the header: byteOffset, byteLength, uncompressedByteLength, three u64 each
constexpr std::size_t LevelIndexEntrySize = 24;

/// The two VkFormat values CE_TextureCompiler writes (vulkan_core.h), as it writes them
constexpr u32 VkFormatR8G8B8A8Unorm = 37;
constexpr u32 VkFormatR8G8B8A8Srgb = 43;

/**
 * @brief Copies one little-endian field out of the file
 * @details memcpy, not a reinterpret_cast: a u64 at an offset that is not a multiple of 8 is a misaligned read, and
 *			reading it through a pointer of the wrong type is undefined behaviour twice over
 */
template <typename T>
T ReadField(const std::span<const std::byte> bytes, const std::size_t offset) {
	T value{};
	std::memcpy(&value, bytes.data() + offset, sizeof(T));
	return value;
}

/**
 * @brief The engine's format for a VkFormat the tool writes
 */
std::optional<Types::PixelFormat> FromVkFormat(const u32 vkFormat) {
	switch (vkFormat) {
		case VkFormatR8G8B8A8Unorm: return Types::PixelFormat::RGBA8Unorm;
		case VkFormatR8G8B8A8Srgb: return Types::PixelFormat::RGBA8UnormSrgb;
		default:
			return std::nullopt;
	}
}

}

std::optional<BakedTexture> BakedTexture::Parse(std::span<const std::byte> bytes, std::string_view name) {
	const auto refuse = [name](const std::string_view reason) -> std::optional<BakedTexture> {
		CE_CORE_ERROR("BakedTexture::Parse: Cannot read '{}' ({})", name, reason);
		return std::nullopt;
	};

	if (bytes.size() < HeaderSize or not std::equal(Ktx2Identifier.begin(), Ktx2Identifier.end(), bytes.begin(),
		[](const u8 expected, const std::byte actual) { return std::to_integer<u8>(actual) == expected; })) [[unlikely]]
		return refuse("not a KTX 2.0 file");

	const u32 vkFormat = ReadField<u32>(bytes, 12);
	const u32 width = ReadField<u32>(bytes, 20);
	const u32 height = ReadField<u32>(bytes, 24);
	const u32 depth = ReadField<u32>(bytes, 28);
	const u32 layerCount = ReadField<u32>(bytes, 32);
	const u32 faceCount = ReadField<u32>(bytes, 36);
	const u32 levelCount = ReadField<u32>(bytes, 40);
	const u32 supercompression = ReadField<u32>(bytes, 44);

	// KTX 2.0 says "0" for a depth or a layer count the texture does not have: 0 and 0 is a plain 2D texture
	if (depth != 0 or layerCount != 0 or faceCount != 1) [[unlikely]]
		return refuse("not a single 2D texture");

	// A supercompressed level would have to be inflated on the CPU before the copy, which is what baking avoids
	if (supercompression != 0) [[unlikely]]
		return refuse("supercompressed");

	const auto format = FromVkFormat(vkFormat);
	if (not format) [[unlikely]]
		return refuse("a format the engine does not load");

	// 0 levels means "generate the chain when loading": the engine bakes the chain so that nothing is generated
	if (width == 0 or height == 0 or levelCount == 0 or levelCount > RHI::GetFullMipLevelCount(width, height)) [[unlikely]]
		return refuse("a size or a level count no texture has");

	if (bytes.size() < HeaderSize + (levelCount * LevelIndexEntrySize)) [[unlikely]]
		return refuse("the level index is cut short");

	BakedTexture texture{
		.width = width,
		.height = height,
		.mipLevelCount = levelCount,
		.format = *format,
	};
	texture.levels.resize(RHI::GetMipChainByteSize(width, height, *format, levelCount));

	// The file keeps the smallest level first, so a viewer can show something before the rest has arrived; the index
	// says where each one is. They are copied out in the order the engine wants, level 0 first
	for (u32 level = 0; level < levelCount; ++level) {
		const std::size_t entry = HeaderSize + (level * LevelIndexEntrySize);
		const u64 byteOffset = ReadField<u64>(bytes, entry);
		const u64 byteLength = ReadField<u64>(bytes, entry + 8);

		const std::size_t destination = RHI::GetMipChainByteSize(width, height, *format, level);
		const std::size_t expectedLength = RHI::GetMipChainByteSize(width, height, *format, level + 1) - destination;

		// Both checks before the copy: a length that is right but points past the end would read outside the file. The
		// second is written as a subtraction so that an offset near the u64 limit cannot overflow the sum
		if (byteLength != expectedLength or byteOffset > bytes.size() or byteLength > bytes.size() - byteOffset) [[unlikely]]
			return refuse("a level does not match the texture's size, or lies outside the file");

		std::memcpy(texture.levels.data() + destination, bytes.data() + byteOffset, expectedLength);
	}

	return texture;
}

}
