//
// Module: CelestialEngine/Engine/Tests/Runtime/Core/Render/Texture
// File: BakedTextureTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#include <CelestialEngine/Core/Render/Texture/BakedTexture.hpp>
#include <CelestialEngine/Tools/Tools.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <vector>

using namespace CE;
using Core::BakedTexture;
using Types::PixelFormat;

namespace {

constexpr u32 VkFormatR8G8B8A8Unorm = 37;
constexpr u32 VkFormatR8G8B8A8Srgb = 43;
constexpr u32 VkFormatR32G32B32A32Sfloat = 109;

/**
 * @struct Ktx2Fields
 * @brief The header fields a test may want to change, set to a valid 4x4 RGBA8 sRGB texture with its 3 levels
 */
struct Ktx2Fields {
	u32 vkFormat = VkFormatR8G8B8A8Srgb;
	u32 width = 4;
	u32 height = 4;
	u32 depth = 0;
	u32 layerCount = 0;
	u32 faceCount = 1;
	u32 levelCount = 3;
	u32 supercompression = 0;
};

/**
 * @brief Writes a little-endian value at an offset of a byte buffer
 */
template <typename T>
void Write(std::vector<std::byte>& bytes, const std::size_t offset, const T value) {
	std::memcpy(bytes.data() + offset, &value, sizeof(T));
}

/**
 * @brief Builds a KTX 2.0 file in memory, laid out as libktx writes it
 * @details Header, level index, then the levels smallest first - the order of the file, not of the engine - with no
 *			DFD or metadata, which the reader skips anyway. Level n is filled with the byte 10 * (n + 1), so a test sees
 *			which level landed where. The index describes levelCount levels of an RGBA8 texture whatever the format
 *			field says, so a refused format is refused for its own sake
 */
std::vector<std::byte> MakeKtx2(const Ktx2Fields& fields) {
	constexpr std::size_t HeaderSize = 80;
	constexpr std::size_t EntrySize = 24;
	const std::size_t indexedLevels = std::max(fields.levelCount, 1u);

	std::vector<std::size_t> sizes;
	for (u32 level = 0; level < indexedLevels; ++level) {
		const std::size_t levelWidth = std::max(fields.width >> level, 1u);
		const std::size_t levelHeight = std::max(fields.height >> level, 1u);
		sizes.push_back(levelWidth * levelHeight * 4);
	}

	std::size_t total = HeaderSize + (indexedLevels * EntrySize);
	for (const std::size_t size : sizes)
		total += size;

	std::vector<std::byte> bytes(total);
	constexpr unsigned char Identifier[12] = {0xAB, 0x4B, 0x54, 0x58, 0x20, 0x32, 0x30, 0xBB, 0x0D, 0x0A, 0x1A, 0x0A};
	std::memcpy(bytes.data(), Identifier, sizeof(Identifier));

	Write<u32>(bytes, 12, fields.vkFormat);
	Write<u32>(bytes, 16, 1); // typeSize
	Write<u32>(bytes, 20, fields.width);
	Write<u32>(bytes, 24, fields.height);
	Write<u32>(bytes, 28, fields.depth);
	Write<u32>(bytes, 32, fields.layerCount);
	Write<u32>(bytes, 36, fields.faceCount);
	Write<u32>(bytes, 40, fields.levelCount);
	Write<u32>(bytes, 44, fields.supercompression);

	// The smallest level first, right after the index
	std::size_t levelData = HeaderSize + (indexedLevels * EntrySize);
	for (std::size_t level = indexedLevels; level-- > 0;) {
		const std::size_t entry = HeaderSize + (level * EntrySize);
		Write<u64>(bytes, entry, levelData);
		Write<u64>(bytes, entry + 8, sizes[level]);
		Write<u64>(bytes, entry + 16, sizes[level]);

		std::fill_n(bytes.begin() + static_cast<std::ptrdiff_t>(levelData), sizes[level], static_cast<std::byte>(10 * (level + 1)));
		levelData += sizes[level];
	}

	return bytes;
}

/**
 * @brief Test fixture for BakedTexture
 * @details Pure parsing, no file and no GPU: the bytes are built in memory. Parse logs every refusal, so the logger is up
 */
class BakedTextureTest: public ::testing::Test {
protected:
	/**
	 * @brief Initialises the logger
	 */
	void SetUp() override { Tools::Log::Init(); }
};

}

// ============================================================================
// Accepted files
// ============================================================================

/**
 * @brief Test that a file as the tool writes it gives back its size, format and level count
 */
TEST_F(BakedTextureTest, Parse_ValidFile_ReadsTheHeader) {
	const auto bytes = MakeKtx2({});
	const auto texture = BakedTexture::Parse(bytes, "valid");

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->width, 4u);
	EXPECT_EQ(texture->height, 4u);
	EXPECT_EQ(texture->mipLevelCount, 3u);
	EXPECT_EQ(texture->format, PixelFormat::RGBA8UnormSrgb);
}

/**
 * @brief Test that the levels come out level 0 first, each right after the one above it
 * @details The file holds them smallest first: 4x4 (64 bytes of 10), 2x2 (16 bytes of 20), 1x1 (4 bytes of 30) must
 *			come out in that order, which is the layout TextureDescriptor::initialData wants for MipSource::InitialData
 */
TEST_F(BakedTextureTest, Parse_ValidFile_PutsLevelZeroFirst) {
	const auto bytes = MakeKtx2({});
	const auto texture = BakedTexture::Parse(bytes, "valid");

	ASSERT_TRUE(texture.has_value());
	ASSERT_EQ(texture->levels.size(), 64u + 16u + 4u);

	EXPECT_TRUE(std::all_of(texture->levels.begin(), texture->levels.begin() + 64, [](const std::byte b) { return b == std::byte{10}; }));
	EXPECT_TRUE(std::all_of(texture->levels.begin() + 64, texture->levels.begin() + 80, [](const std::byte b) { return b == std::byte{20}; }));
	EXPECT_TRUE(std::all_of(texture->levels.begin() + 80, texture->levels.end(), [](const std::byte b) { return b == std::byte{30}; }));
}

/**
 * @brief Test that a linear texture is RGBA8Unorm: the same bytes, read without the sRGB curve
 */
TEST_F(BakedTextureTest, Parse_UnormFormat_IsRgba8Unorm) {
	const auto bytes = MakeKtx2({.vkFormat = VkFormatR8G8B8A8Unorm});
	const auto texture = BakedTexture::Parse(bytes, "linear");

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->format, PixelFormat::RGBA8Unorm);
}

/**
 * @brief Test that a texture that is not square keeps both sides through the chain: 4x2 -> 2x1 -> 1x1
 */
TEST_F(BakedTextureTest, Parse_Rectangle_SizesEveryLevelFromBothSides) {
	const auto bytes = MakeKtx2({.width = 4, .height = 2, .levelCount = 3});
	const auto texture = BakedTexture::Parse(bytes, "rectangle");

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->levels.size(), 32u + 8u + 4u);
}

/**
 * @brief Test that a texture of one level, with no chain, is accepted
 */
TEST_F(BakedTextureTest, Parse_OneLevel_IsAccepted) {
	const auto bytes = MakeKtx2({.levelCount = 1});
	const auto texture = BakedTexture::Parse(bytes, "one level");

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->mipLevelCount, 1u);
	EXPECT_EQ(texture->levels.size(), 64u);
}

// ============================================================================
// Refused files
// ============================================================================

/**
 * @brief Test that bytes without the KTX 2.0 identifier are refused - a PNG renamed to .ktx2, for one
 */
TEST_F(BakedTextureTest, Parse_WrongIdentifier_IsRefused) {
	auto bytes = MakeKtx2({});
	bytes[5] = std::byte{'1'}; // «KTX 10»: the first version of the format

	EXPECT_FALSE(BakedTexture::Parse(bytes, "KTX 1").has_value());
}

/**
 * @brief Test that a file shorter than its header is refused before any field is read
 */
TEST_F(BakedTextureTest, Parse_ShorterThanTheHeader_IsRefused) {
	auto bytes = MakeKtx2({});
	bytes.resize(40);

	EXPECT_FALSE(BakedTexture::Parse(bytes, "short").has_value());
	EXPECT_FALSE(BakedTexture::Parse({}, "empty").has_value());
}

/**
 * @brief Test that a supercompressed file is refused: its levels would need inflating on the CPU first
 */
TEST_F(BakedTextureTest, Parse_Supercompressed_IsRefused) {
	const auto bytes = MakeKtx2({.supercompression = 2}); // Zstandard

	EXPECT_FALSE(BakedTexture::Parse(bytes, "zstd").has_value());
}

/**
 * @brief Test that a format the engine has no PixelFormat for is refused
 */
TEST_F(BakedTextureTest, Parse_UnknownFormat_IsRefused) {
	const auto bytes = MakeKtx2({.vkFormat = VkFormatR32G32B32A32Sfloat});

	EXPECT_FALSE(BakedTexture::Parse(bytes, "float").has_value());
}

/**
 * @brief Test that a level count of 0 - "generate the mips when loading" in KTX 2.0 - is refused
 */
TEST_F(BakedTextureTest, Parse_ZeroLevels_IsRefused) {
	const auto bytes = MakeKtx2({.levelCount = 0});

	EXPECT_FALSE(BakedTexture::Parse(bytes, "zero levels").has_value());
}

/**
 * @brief Test that more levels than the texture can have are refused: a 4x4 has 3
 */
TEST_F(BakedTextureTest, Parse_TooManyLevels_IsRefused) {
	const auto bytes = MakeKtx2({.levelCount = 4});

	EXPECT_FALSE(BakedTexture::Parse(bytes, "four levels").has_value());
}

/**
 * @brief Test that arrays, cube maps and 3D textures are refused: the engine loads plain 2D textures only
 */
TEST_F(BakedTextureTest, Parse_NotA2DTexture_IsRefused) {
	EXPECT_FALSE(BakedTexture::Parse(MakeKtx2({.layerCount = 2}), "array").has_value());
	EXPECT_FALSE(BakedTexture::Parse(MakeKtx2({.faceCount = 6}), "cube").has_value());
	EXPECT_FALSE(BakedTexture::Parse(MakeKtx2({.depth = 4}), "3D").has_value());
}

/**
 * @brief Test that a file cut inside its level index is refused
 */
TEST_F(BakedTextureTest, Parse_IndexCutShort_IsRefused) {
	auto bytes = MakeKtx2({});
	bytes.resize(80 + 24 + 10);

	EXPECT_FALSE(BakedTexture::Parse(bytes, "cut index").has_value());
}

/**
 * @brief Test that a level that points past the end of the file is refused, not read
 */
TEST_F(BakedTextureTest, Parse_LevelOutsideTheFile_IsRefused) {
	auto bytes = MakeKtx2({});
	Write<u64>(bytes, 80, bytes.size() - 8); // level 0: 64 bytes from 8 before the end

	EXPECT_FALSE(BakedTexture::Parse(bytes, "outside").has_value());
}

/**
 * @brief Test that an offset near the u64 limit is refused rather than wrapping round in the bounds check
 */
TEST_F(BakedTextureTest, Parse_LevelOffsetOverflow_IsRefused) {
	auto bytes = MakeKtx2({});
	Write<u64>(bytes, 80, ~u64{0} - 16);

	EXPECT_FALSE(BakedTexture::Parse(bytes, "overflow").has_value());
}

/**
 * @brief Test that a level whose length disagrees with the texture's size is refused
 */
TEST_F(BakedTextureTest, Parse_LevelOfTheWrongLength_IsRefused) {
	auto bytes = MakeKtx2({});
	Write<u64>(bytes, 80 + 24 + 8, 12); // level 1: 12 bytes instead of 16

	EXPECT_FALSE(BakedTexture::Parse(bytes, "wrong length").has_value());
}
