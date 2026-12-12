//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Upload
// File: TextureFileSourceTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-12
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include <CelestialEngine/RHI/Upload/I_UploadQueue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <vector>

using namespace CE;
using RHI::MipSource;
using RHI::TextureDescriptor;
using RHI::TextureFileLevel;
using RHI::TextureFileSource;
using Types::PixelFormat;
using Types::TextureUsage;

namespace {

/**
 * @brief Test fixture for TextureFileSource::IsValidFor: whether a file's levels fit the texture they are loaded into
 * @details Pure checks, no device: what every backend's UploadTextureFromFile refuses before it opens the file
 */
class TextureFileSourceTest: public ::testing::Test {
protected:
	/**
	 * @brief An 8x8 ASTC texture of 4 levels, sampled only, its levels from a file: the shape a GPU-ready copy has
	 * @return TextureDescriptor The descriptor
	 */
	static TextureDescriptor MakeDescriptor() {
		TextureDescriptor descriptor{};
		descriptor.width = 8;
		descriptor.height = 8;
		descriptor.mipLevelCount = 4;
		descriptor.mipSource = MipSource::InitialData;
		descriptor.format = PixelFormat::ASTC4x4RGBAUnormSrgb;
		descriptor.usage = TextureUsage::ShaderRead;
		return descriptor;
	}

	/// The four levels as the file keeps them: 64 bytes for 8x8 (4 blocks), then one block each, smallest first
	std::vector<TextureFileLevel> levels{
		{.offset = 256, .size = 64},
		{.offset = 240, .size = 16},
		{.offset = 224, .size = 16},
		{.offset = 208, .size = 16},
	};

	/**
	 * @brief The source over the fixture's levels
	 * @return TextureFileSource The source
	 */
	[[nodiscard]] TextureFileSource MakeSource() const {
		return {.virtualPath = "test://Texture.astc.ktx2", .levels = levels};
	}
};

}

/**
 * @brief Test that a file whose every level has the size the format gives it fits, whatever order they are stored in
 */
TEST_F(TextureFileSourceTest, IsValidFor_EveryLevelOfItsSize_IsTrue) {
	EXPECT_TRUE(MakeSource().IsValidFor(MakeDescriptor()));
}

/**
 * @brief Test that one level count too few or too many is refused: the texture would keep levels nothing writes
 */
TEST_F(TextureFileSourceTest, IsValidFor_LevelCountDiffers_IsFalse) {
	auto descriptor = MakeDescriptor();
	descriptor.mipLevelCount = 3;
	EXPECT_FALSE(MakeSource().IsValidFor(descriptor));

	levels.pop_back();
	EXPECT_FALSE(MakeSource().IsValidFor(MakeDescriptor()));
}

/**
 * @brief Test that a level of the wrong length is refused: the GPU would read past it, or leave texels unwritten
 * @details A 2x2 level is still a whole 16-byte block, and 4 bytes - its texels counted as RGBA8 - is refused
 */
TEST_F(TextureFileSourceTest, IsValidFor_LevelOfTheWrongSize_IsFalse) {
	levels[2].size = 4;

	EXPECT_FALSE(MakeSource().IsValidFor(MakeDescriptor()));
}

/**
 * @brief Test that the levels must come from the file alone: no initial data, no generated chain
 */
TEST_F(TextureFileSourceTest, IsValidFor_LevelsFromElsewhere_IsFalse) {
	auto generated = MakeDescriptor();
	generated.mipSource = MipSource::Generate;
	EXPECT_FALSE(MakeSource().IsValidFor(generated));

	constexpr std::array<std::byte, 112> data{};
	auto withData = MakeDescriptor();
	withData.initialData = data;
	EXPECT_FALSE(MakeSource().IsValidFor(withData));
}

/**
 * @brief Test that a block-compressed texture something would render into is refused, as UploadTexture refuses it
 */
TEST_F(TextureFileSourceTest, IsValidFor_BlockCompressedRenderTarget_IsFalse) {
	auto descriptor = MakeDescriptor();
	descriptor.usage = TextureUsage::RenderTarget | TextureUsage::ShaderRead;

	EXPECT_FALSE(MakeSource().IsValidFor(descriptor));
}

/**
 * @brief Test that a texture of no size, or with more levels than its full chain, is refused
 */
TEST_F(TextureFileSourceTest, IsValidFor_ImpossibleTexture_IsFalse) {
	auto empty = MakeDescriptor();
	empty.width = 0;
	EXPECT_FALSE(MakeSource().IsValidFor(empty));

	levels.push_back({.offset = 0, .size = 16});
	auto tooManyLevels = MakeDescriptor();
	tooManyLevels.mipLevelCount = 5; // 8x8 has 4
	EXPECT_FALSE(MakeSource().IsValidFor(tooManyLevels));
}

/**
 * @brief Test that a plain format is measured in texels: an 8x8 RGBA8 level 0 is 256 bytes, its 1x1 level 4
 */
TEST_F(TextureFileSourceTest, IsValidFor_PlainFormat_UsesItsTexelSize) {
	auto descriptor = MakeDescriptor();
	descriptor.format = PixelFormat::RGBA8UnormSrgb;
	levels = {{.offset = 0, .size = 256}, {.offset = 256, .size = 64}, {.offset = 320, .size = 16}, {.offset = 336, .size = 4}};

	EXPECT_TRUE(MakeSource().IsValidFor(descriptor));
}
