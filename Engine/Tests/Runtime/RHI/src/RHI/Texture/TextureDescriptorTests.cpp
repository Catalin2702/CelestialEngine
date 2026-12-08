//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Texture
// File: TextureDescriptorTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-11-30
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#include <CelestialEngine/RHI/Texture/I_Texture.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>

using CE::RHI::GetFullMipLevelCount;
using CE::RHI::GetMipChainByteSize;
using CE::RHI::GetMipLevelExtent;
using CE::RHI::MipSource;
using CE::RHI::TextureDescriptor;
using CE::Types::PixelFormat;

namespace {

/**
 * @brief Test fixture for the texture descriptor's mip chain
 * @details Pure value checks, no device: what every backend validates before allocating, so a wrong count is refused
 *			the same way on Metal and OpenGL
 */
class TextureDescriptorTest: public ::testing::Test {};

/// 4x4 RGBA8 texels, enough for every descriptor below that needs initial data
constexpr std::array<std::byte, 4 * 4 * 4> Texels{};
/// The whole chain of the same texture: 4x4, 2x2 and 1x1 RGBA8 one after the other, 64 + 16 + 4 bytes
constexpr std::array<std::byte, 84> ChainTexels{};

/**
 * @brief A 4x4 RGBA8 descriptor with the given level count, with or without the texels
 * @details Filled field by field rather than with designated initializers, which would have to name debugName too
 *			(-Wmissing-designated-field-initializers)
 */
TextureDescriptor Make4x4(const u32 mipLevelCount, const bool withData) {
	TextureDescriptor descriptor{};
	descriptor.width = 4;
	descriptor.height = 4;
	descriptor.mipLevelCount = mipLevelCount;
	descriptor.format = PixelFormat::RGBA8Unorm;
	if (withData)
		descriptor.initialData = Texels;
	return descriptor;
}

}

// ============================================================================
// Full Mip Chain Tests
// ============================================================================

/**
 * @brief Test the level count of square power-of-two textures: log2 of the side, plus the full-size level
 */
TEST_F(TextureDescriptorTest, GetFullMipLevelCount_PowerOfTwo_IsLog2PlusOne) {
	EXPECT_EQ(GetFullMipLevelCount(1, 1), 1u);
	EXPECT_EQ(GetFullMipLevelCount(2, 2), 2u);
	EXPECT_EQ(GetFullMipLevelCount(256, 256), 9u);
	EXPECT_EQ(GetFullMipLevelCount(1024, 1024), 11u);
}

/**
 * @brief Test that the longest side decides the count
 * @details The short side stops at 1 and stays there while the long one keeps halving: 1024x1 still has 11 levels
 */
TEST_F(TextureDescriptorTest, GetFullMipLevelCount_Rectangle_FollowsTheLongestSide) {
	EXPECT_EQ(GetFullMipLevelCount(1024, 1), 11u);
	EXPECT_EQ(GetFullMipLevelCount(1, 1024), 11u);
	EXPECT_EQ(GetFullMipLevelCount(512, 128), 10u);
}

/**
 * @brief Test sides that are not powers of two: halving rounds down, 5 -> 2 -> 1
 */
TEST_F(TextureDescriptorTest, GetFullMipLevelCount_NotPowerOfTwo_RoundsDown) {
	EXPECT_EQ(GetFullMipLevelCount(5, 3), 3u);
	EXPECT_EQ(GetFullMipLevelCount(1000, 600), 10u);
	EXPECT_EQ(GetFullMipLevelCount(1023, 1), 10u);
}

/**
 * @brief Test that a zero-sized texture has no levels at all
 */
TEST_F(TextureDescriptorTest, GetFullMipLevelCount_ZeroSize_IsZero) {
	EXPECT_EQ(GetFullMipLevelCount(0, 0), 0u);
}

// ============================================================================
// Mip Level Count Validation Tests
// ============================================================================

/**
 * @brief Test that a descriptor left at its defaults asks for one level, which is valid with or without data
 */
TEST_F(TextureDescriptorTest, MipLevelCount_DefaultsToOneLevel) {
	TextureDescriptor descriptor{};
	descriptor.width = 4;
	descriptor.height = 4;

	EXPECT_EQ(descriptor.mipLevelCount, 1u);
	EXPECT_TRUE(descriptor.IsValidMipLevelCount());

	descriptor.initialData = Texels;
	EXPECT_TRUE(descriptor.IsValidMipLevelCount());
}

/**
 * @brief Test that a chain built from initial data is valid up to the full count
 */
TEST_F(TextureDescriptorTest, MipLevelCount_UpToTheFullChainWithData_IsValid) {
	EXPECT_TRUE(Make4x4(2, true).IsValidMipLevelCount());
	EXPECT_TRUE(Make4x4(GetFullMipLevelCount(4, 4), true).IsValidMipLevelCount());
}

/**
 * @brief Test that a chain longer than the texture can have is refused
 * @details A 4x4 texture has 3 levels (4, 2, 1); a fourth would be smaller than one texel
 */
TEST_F(TextureDescriptorTest, MipLevelCount_BeyondTheFullChain_IsInvalid) {
	EXPECT_FALSE(Make4x4(4, true).IsValidMipLevelCount());
}

/**
 * @brief Test that zero levels is refused: a texture has at least its full-size image
 */
TEST_F(TextureDescriptorTest, MipLevelCount_Zero_IsInvalid) {
	EXPECT_FALSE(Make4x4(0, true).IsValidMipLevelCount());
}

/**
 * @brief Test that a chain without initial data is refused
 * @details The levels are generated from the uploaded image at creation; a render target has nothing to build them
 *			from yet, and its levels would stay undefined
 */
TEST_F(TextureDescriptorTest, MipLevelCount_ChainWithoutData_IsInvalid) {
	EXPECT_FALSE(Make4x4(3, false).IsValidMipLevelCount());
}

// ============================================================================
// Mip Level Size Tests
// ============================================================================

/**
 * @brief Test that a side halves at every level, rounding down, and stops at 1
 */
TEST_F(TextureDescriptorTest, GetMipLevelExtent_HalvesAndStopsAtOne) {
	EXPECT_EQ(GetMipLevelExtent(5, 0), 5u);
	EXPECT_EQ(GetMipLevelExtent(5, 1), 2u);
	EXPECT_EQ(GetMipLevelExtent(5, 2), 1u);
	EXPECT_EQ(GetMipLevelExtent(5, 3), 1u);
}

/**
 * @brief Test that a level far past the chain is 1, not the result of an undefined shift
 */
TEST_F(TextureDescriptorTest, GetMipLevelExtent_LevelPastThirtyTwo_IsOne) {
	EXPECT_EQ(GetMipLevelExtent(1024, 32), 1u);
	EXPECT_EQ(GetMipLevelExtent(1024, 40), 1u);
}

/**
 * @brief Test that a side of zero stays zero at every level, so a zero-sized texture never measures any bytes
 */
TEST_F(TextureDescriptorTest, GetMipLevelExtent_ZeroSide_StaysZero) {
	EXPECT_EQ(GetMipLevelExtent(0, 0), 0u);
	EXPECT_EQ(GetMipLevelExtent(0, 3), 0u);
}

/**
 * @brief Test the size of the first levels of a chain: 64 + 16 + 4 bytes for a 4x4 RGBA8
 * @details The size of the first n levels is also where level n starts, which is how the backends find a level
 */
TEST_F(TextureDescriptorTest, GetMipChainByteSize_SumsTheLevels) {
	EXPECT_EQ(GetMipChainByteSize(4, 4, PixelFormat::RGBA8Unorm, 0), 0u);
	EXPECT_EQ(GetMipChainByteSize(4, 4, PixelFormat::RGBA8Unorm, 1), 64u);
	EXPECT_EQ(GetMipChainByteSize(4, 4, PixelFormat::RGBA8Unorm, 2), 80u);
	EXPECT_EQ(GetMipChainByteSize(4, 4, PixelFormat::RGBA8Unorm, 3), 84u);
}

/**
 * @brief Test a chain that is not square and not a power of two: 5x3 -> 2x1 -> 1x1, each side halved on its own
 */
TEST_F(TextureDescriptorTest, GetMipChainByteSize_Rectangle_HalvesEachSide) {
	EXPECT_EQ(GetMipChainByteSize(5, 3, PixelFormat::RGBA8Unorm, 3), (5u * 3u * 4u) + (2u * 1u * 4u) + (1u * 1u * 4u));
	EXPECT_EQ(GetMipChainByteSize(5, 3, PixelFormat::R8Unorm, 3), (5u * 3u) + (2u * 1u) + 1u);
}

// ============================================================================
// Mip Source Tests
// ============================================================================

/**
 * @brief Test that a descriptor generates its chain unless told otherwise: the behaviour before MipSource existed
 */
TEST_F(TextureDescriptorTest, MipSource_DefaultsToGenerate) {
	EXPECT_EQ(TextureDescriptor{}.mipSource, MipSource::Generate);
	EXPECT_EQ(Make4x4(3, true).GetInitialDataLevelCount(), 1u);
}

/**
 * @brief Test that a generated chain takes level 0 alone, and refuses the whole chain
 */
TEST_F(TextureDescriptorTest, InitialData_Generate_IsLevelZeroOnly) {
	auto descriptor = Make4x4(3, true);
	EXPECT_TRUE(descriptor.IsEmptyOrValidInitialData());

	descriptor.initialData = ChainTexels;
	EXPECT_FALSE(descriptor.IsEmptyOrValidInitialData());
}

/**
 * @brief Test that a baked chain takes every level, and refuses level 0 alone
 */
TEST_F(TextureDescriptorTest, InitialData_InitialData_IsTheWholeChain) {
	auto descriptor = Make4x4(3, true);
	descriptor.mipSource = MipSource::InitialData;
	EXPECT_EQ(descriptor.GetInitialDataLevelCount(), 3u);
	EXPECT_FALSE(descriptor.IsEmptyOrValidInitialData());

	descriptor.initialData = ChainTexels;
	EXPECT_TRUE(descriptor.IsEmptyOrValidInitialData());
	EXPECT_TRUE(descriptor.IsValidMipLevelCount());
}

/**
 * @brief Test that a baked "chain" of one level is just the image: the source changes nothing there
 */
TEST_F(TextureDescriptorTest, InitialData_InitialDataWithOneLevel_IsLevelZero) {
	auto descriptor = Make4x4(1, true);
	descriptor.mipSource = MipSource::InitialData;

	EXPECT_TRUE(descriptor.IsEmptyOrValidInitialData());
	EXPECT_FALSE(descriptor.NeedsMipGeneration());
}

/**
 * @brief Test that only a generated chain of more than one level asks the backend to compute anything
 */
TEST_F(TextureDescriptorTest, NeedsMipGeneration_OnlyForAGeneratedChain) {
	EXPECT_FALSE(Make4x4(1, true).NeedsMipGeneration());
	EXPECT_TRUE(Make4x4(3, true).NeedsMipGeneration());

	auto baked = Make4x4(3, true);
	baked.mipSource = MipSource::InitialData;
	EXPECT_FALSE(baked.NeedsMipGeneration());
}

/**
 * @brief Test that a baked chain without data is refused like a generated one: there is nothing to copy either way
 */
TEST_F(TextureDescriptorTest, MipLevelCount_BakedChainWithoutData_IsInvalid) {
	auto descriptor = Make4x4(3, false);
	descriptor.mipSource = MipSource::InitialData;

	EXPECT_FALSE(descriptor.IsValidMipLevelCount());
}
