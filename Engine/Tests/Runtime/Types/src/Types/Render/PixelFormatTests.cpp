//
// Module: CelestialEngine/Engine/Tests/Runtime/Types/Render
// File: PixelFormatTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-09-05
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include <CelestialEngine/Types/Render/PixelFormat.hpp>

#include <gtest/gtest.h>

#include <format>

using namespace CE::Types;

namespace {

/**
 * @brief Test fixture for the pixel format queries
 */
class PixelFormatTest: public ::testing::Test {};

}

// ============================================================================
// Depth Tests
// ============================================================================

/**
 * @brief Test that every Depth* format is reported as a depth format
 */
TEST_F(PixelFormatTest, IsDepthFormat_TrueForEveryDepthFormat) {
	EXPECT_TRUE(IsDepthFormat(PixelFormat::Depth16Unorm));
	EXPECT_TRUE(IsDepthFormat(PixelFormat::Depth32Float));
	EXPECT_TRUE(IsDepthFormat(PixelFormat::Depth24UnormStencil8));
	EXPECT_TRUE(IsDepthFormat(PixelFormat::Depth32FloatStencil8));
}

/**
 * @brief Test that color formats and None are not depth formats
 */
TEST_F(PixelFormatTest, IsDepthFormat_FalseForColorFormatsAndNone) {
	EXPECT_FALSE(IsDepthFormat(PixelFormat::None));
	EXPECT_FALSE(IsDepthFormat(PixelFormat::RGBA8Unorm));
	EXPECT_FALSE(IsDepthFormat(PixelFormat::BGRA8UnormSrgb));
	EXPECT_FALSE(IsDepthFormat(PixelFormat::RGBA16Float));
	EXPECT_FALSE(IsDepthFormat(PixelFormat::R32Float));
}

/**
 * @brief Test that only the two combined formats report a stencil
 * @details A depth format is not a stencil format: Depth32Float is the default the swapchain allocates and has no
 *			stencil plane, so a pass that clears one against it is asking for something that is not there
 */
TEST_F(PixelFormatTest, HasStencil_OnlyForTheCombinedFormats) {
	EXPECT_TRUE(HasStencil(PixelFormat::Depth24UnormStencil8));
	EXPECT_TRUE(HasStencil(PixelFormat::Depth32FloatStencil8));

	EXPECT_FALSE(HasStencil(PixelFormat::Depth16Unorm));
	EXPECT_FALSE(HasStencil(PixelFormat::Depth32Float));
	EXPECT_FALSE(HasStencil(PixelFormat::RGBA8Unorm));
	EXPECT_FALSE(HasStencil(PixelFormat::None));
}

/**
 * @brief Test that every format carrying a stencil is also a depth format
 */
TEST_F(PixelFormatTest, HasStencil_ImpliesIsDepthFormat) {
	for (const auto format: {PixelFormat::Depth24UnormStencil8, PixelFormat::Depth32FloatStencil8})
		EXPECT_TRUE(IsDepthFormat(format)) << "stencil format " << format_as(format) << " is not a depth format";
}

// ============================================================================
// Footprint Tests
// ============================================================================

/**
 * @brief Test the byte footprint of the formats the engine actually allocates
 */
TEST_F(PixelFormatTest, GetBytesPerPixel_MatchesTheFormatWidth) {
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::R8Unorm), 1u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::RG8Unorm), 2u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::Depth16Unorm), 2u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::RGBA8Unorm), 4u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::BGRA8Unorm), 4u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::Depth32Float), 4u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::RGBA16Float), 8u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::RGBA32Float), 16u);
}

/**
 * @brief Test that the sRGB variants cost the same as their linear counterparts
 * @details The transfer function is applied by the sampling hardware, not stored: an sRGB format that measured
 *			differently would mean the conversion had been baked into the layout
 */
TEST_F(PixelFormatTest, GetBytesPerPixel_SrgbCostsTheSameAsLinear) {
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::RGBA8UnormSrgb), GetBytesPerPixel(PixelFormat::RGBA8Unorm));
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::BGRA8UnormSrgb), GetBytesPerPixel(PixelFormat::BGRA8Unorm));
}

/**
 * @brief Test that the packed formats are the cheap alternatives they exist to be
 * @details RGB10A2 and RG11B10 both fit in a 32-bit word - that is their whole reason for existing next to
 *			RGBA16Float, which costs twice as much for the same dynamic range
 */
TEST_F(PixelFormatTest, GetBytesPerPixel_PackedFormatsFitInOneWord) {
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::RGB10A2Unorm), 4u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::RG11B10Float), 4u);
	EXPECT_LT(GetBytesPerPixel(PixelFormat::RG11B10Float), GetBytesPerPixel(PixelFormat::RGBA16Float));
}

/**
 * @brief Test that a format of None measures nothing
 */
TEST_F(PixelFormatTest, GetBytesPerPixel_NoneIsZero) {
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::None), 0u);
}

// ============================================================================
// sRGB Tests
// ============================================================================

/**
 * @brief Test that only the sRGB formats are reported as sRGB: the two 8-bit ones and the two block-compressed ones
 * @details Float formats store linear light as it is and need no curve; the plain formats are what the sRGB ones are
 *			twins of, and must not be mistaken for them - OpenGL turns encoding on from this answer
 */
TEST_F(PixelFormatTest, IsSrgb_TrueOnlyForTheSrgbFormats) {
	EXPECT_TRUE(IsSrgb(PixelFormat::RGBA8UnormSrgb));
	EXPECT_TRUE(IsSrgb(PixelFormat::BGRA8UnormSrgb));
	EXPECT_TRUE(IsSrgb(PixelFormat::BC3RGBAUnormSrgb));
	EXPECT_TRUE(IsSrgb(PixelFormat::BC7RGBAUnormSrgb));
	EXPECT_TRUE(IsSrgb(PixelFormat::ASTC4x4RGBAUnormSrgb));

	EXPECT_FALSE(IsSrgb(PixelFormat::RGBA8Unorm));
	EXPECT_FALSE(IsSrgb(PixelFormat::BGRA8Unorm));
	EXPECT_FALSE(IsSrgb(PixelFormat::BC3RGBAUnorm));
	EXPECT_FALSE(IsSrgb(PixelFormat::BC7RGBAUnorm));
	EXPECT_FALSE(IsSrgb(PixelFormat::ASTC4x4RGBAUnorm));
	EXPECT_FALSE(IsSrgb(PixelFormat::RGBA16Float));
	EXPECT_FALSE(IsSrgb(PixelFormat::Depth32Float));
	EXPECT_FALSE(IsSrgb(PixelFormat::None));
}

/**
 * @brief Test that WithSrgb gives the sRGB twin of the 8-bit color formats, keeping the channel order
 * @details The renderer builds its scene target from the swapchain's format through this: a BGRA swapchain must give
 *			a BGRA scene target, or the composite would swap red and blue
 */
TEST_F(PixelFormatTest, WithSrgb_GivesTheTwinWithTheSameChannelOrder) {
	EXPECT_EQ(WithSrgb(PixelFormat::RGBA8Unorm), PixelFormat::RGBA8UnormSrgb);
	EXPECT_EQ(WithSrgb(PixelFormat::BGRA8Unorm), PixelFormat::BGRA8UnormSrgb);
}

/**
 * @brief Test that WithSrgb and WithoutSrgb move a block format to its twin of the same block layout
 * @details A color texture is transcoded into the plain format the device has and made sRGB afterwards: a twin of
 *			another compression would read the blocks with the wrong decoder
 */
TEST_F(PixelFormatTest, WithSrgb_BlockFormatsKeepTheirCompression) {
	EXPECT_EQ(WithSrgb(PixelFormat::BC3RGBAUnorm), PixelFormat::BC3RGBAUnormSrgb);
	EXPECT_EQ(WithSrgb(PixelFormat::BC7RGBAUnorm), PixelFormat::BC7RGBAUnormSrgb);
	EXPECT_EQ(WithoutSrgb(PixelFormat::BC3RGBAUnormSrgb), PixelFormat::BC3RGBAUnorm);
	EXPECT_EQ(WithoutSrgb(PixelFormat::BC7RGBAUnormSrgb), PixelFormat::BC7RGBAUnorm);
	EXPECT_EQ(WithSrgb(PixelFormat::ASTC4x4RGBAUnorm), PixelFormat::ASTC4x4RGBAUnormSrgb);
	EXPECT_EQ(WithoutSrgb(PixelFormat::ASTC4x4RGBAUnormSrgb), PixelFormat::ASTC4x4RGBAUnorm);
}

/**
 * @brief Test that WithSrgb leaves alone a format that already is sRGB, or has no twin
 * @details A float target already holds linear values with enough precision: the scene would be stored in it as it is,
 *			so "itself" is the right answer, and None would make the renderer fail to build its target
 */
TEST_F(PixelFormatTest, WithSrgb_LeavesOtherFormatsUnchanged) {
	EXPECT_EQ(WithSrgb(PixelFormat::RGBA8UnormSrgb), PixelFormat::RGBA8UnormSrgb);
	EXPECT_EQ(WithSrgb(PixelFormat::RGBA16Float), PixelFormat::RGBA16Float);
	EXPECT_EQ(WithSrgb(PixelFormat::R8Unorm), PixelFormat::R8Unorm);
	EXPECT_EQ(WithSrgb(PixelFormat::Depth32Float), PixelFormat::Depth32Float);
	EXPECT_EQ(WithSrgb(PixelFormat::None), PixelFormat::None);
}

/**
 * @brief Test that WithoutSrgb undoes WithSrgb, and leaves every other format as it is
 * @details It is the format of the view the ImGui overlay draws through on Metal: the same bytes, written as they are
 */
TEST_F(PixelFormatTest, WithoutSrgb_IsTheInverseOfWithSrgb) {
	EXPECT_EQ(WithoutSrgb(PixelFormat::RGBA8UnormSrgb), PixelFormat::RGBA8Unorm);
	EXPECT_EQ(WithoutSrgb(PixelFormat::BGRA8UnormSrgb), PixelFormat::BGRA8Unorm);
	EXPECT_EQ(WithoutSrgb(PixelFormat::BGRA8Unorm), PixelFormat::BGRA8Unorm);
	EXPECT_EQ(WithoutSrgb(PixelFormat::RGBA16Float), PixelFormat::RGBA16Float);

	for (const auto format: {PixelFormat::RGBA8Unorm, PixelFormat::BGRA8Unorm})
		EXPECT_EQ(WithoutSrgb(WithSrgb(format)), format) << std::format("{}", format);
}

/**
 * @brief Test that a format and its sRGB twin take the same number of bytes
 * @details The twin is a different way of reading the same memory, which is what lets Metal view one as the other
 */
TEST_F(PixelFormatTest, WithSrgb_KeepsTheSize) {
	EXPECT_EQ(GetBytesPerPixel(WithSrgb(PixelFormat::RGBA8Unorm)), GetBytesPerPixel(PixelFormat::RGBA8Unorm));
	EXPECT_EQ(GetBytesPerPixel(WithSrgb(PixelFormat::BGRA8Unorm)), GetBytesPerPixel(PixelFormat::BGRA8Unorm));
}

// ============================================================================
// Block Tests
// ============================================================================

/**
 * @brief Test that only the BC formats are block-compressed
 * @details The backends switch to glCompressedTexImage2D and refuse render targets and generated mips on this answer
 */
TEST_F(PixelFormatTest, IsBlockCompressed_TrueOnlyForTheBcFormats) {
	for (const auto format: {PixelFormat::BC3RGBAUnorm, PixelFormat::BC3RGBAUnormSrgb, PixelFormat::BC7RGBAUnorm, PixelFormat::BC7RGBAUnormSrgb,
		PixelFormat::ASTC4x4RGBAUnorm, PixelFormat::ASTC4x4RGBAUnormSrgb})
		EXPECT_TRUE(IsBlockCompressed(format)) << std::format("{}", format);

	for (const auto format: {PixelFormat::None, PixelFormat::R8Unorm, PixelFormat::RGBA8Unorm, PixelFormat::RGBA8UnormSrgb,
		PixelFormat::RGBA32Float, PixelFormat::Depth32Float})
		EXPECT_FALSE(IsBlockCompressed(format)) << std::format("{}", format);
}

/**
 * @brief Test that BC3, BC7 and ASTC 4x4 store 4x4 texels in 16 bytes: one byte a texel, a quarter of RGBA8
 */
TEST_F(PixelFormatTest, GetTexelBlock_BcIsFourByFourInSixteenBytes) {
	for (const auto format: {PixelFormat::BC3RGBAUnorm, PixelFormat::BC3RGBAUnormSrgb, PixelFormat::BC7RGBAUnorm, PixelFormat::BC7RGBAUnormSrgb,
		PixelFormat::ASTC4x4RGBAUnorm, PixelFormat::ASTC4x4RGBAUnormSrgb}) {
		const auto [width, height, byteSize] = GetTexelBlock(format);
		EXPECT_EQ(width, 4u) << std::format("{}", format);
		EXPECT_EQ(height, 4u) << std::format("{}", format);
		EXPECT_EQ(byteSize, 16u) << std::format("{}", format);
	}
}

/**
 * @brief Test that a plain format is a 1x1 block of its texel size, so one arithmetic serves both kinds
 */
TEST_F(PixelFormatTest, GetTexelBlock_PlainFormatIsOneTexel) {
	for (const auto format: {PixelFormat::R8Unorm, PixelFormat::RGBA8UnormSrgb, PixelFormat::RGBA16Float, PixelFormat::RGBA32Float}) {
		const auto [width, height, byteSize] = GetTexelBlock(format);
		EXPECT_EQ(width, 1u) << std::format("{}", format);
		EXPECT_EQ(height, 1u) << std::format("{}", format);
		EXPECT_EQ(byteSize, GetBytesPerPixel(format)) << std::format("{}", format);
	}

	EXPECT_EQ(GetTexelBlock(PixelFormat::None).byteSize, 0u);
}

/**
 * @brief Test that a block format has no size per texel: a texel of BC7 cannot be addressed on its own
 * @details A caller that multiplied texels by GetBytesPerPixel for a BC format would get 0 bytes, not a wrong guess
 */
TEST_F(PixelFormatTest, GetBytesPerPixel_BlockFormatsAreZero) {
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::BC3RGBAUnorm), 0u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::BC7RGBAUnormSrgb), 0u);
	EXPECT_EQ(GetBytesPerPixel(PixelFormat::ASTC4x4RGBAUnorm), 0u);
}

// ============================================================================
// Naming Tests
// ============================================================================

/**
 * @brief Test that a format names itself, both through format_as and through std::format
 */
TEST_F(PixelFormatTest, Formatter_NamesTheFormat) {
	EXPECT_EQ(format_as(PixelFormat::BGRA8Unorm), "BGRA8Unorm");
	EXPECT_EQ(format_as(PixelFormat::None), "None");
	EXPECT_EQ(std::format("{}", PixelFormat::Depth32Float), "Depth32Float");
	EXPECT_EQ(std::format("{}", PixelFormat::BC7RGBAUnormSrgb), "BC7RGBAUnormSrgb");
	EXPECT_EQ(format_as(PixelFormat::BC3RGBAUnorm), "BC3RGBAUnorm");
	EXPECT_EQ(std::format("{}", PixelFormat::ASTC4x4RGBAUnormSrgb), "ASTC4x4RGBAUnormSrgb");
	EXPECT_EQ(format_as(PixelFormat::ASTC4x4RGBAUnorm), "ASTC4x4RGBAUnorm");
}

/**
 * @brief Test that a value outside the enum names itself rather than reading past the table
 */
TEST_F(PixelFormatTest, Formatter_UnknownValueIsNamedUnknown) {
	EXPECT_EQ(format_as(static_cast<PixelFormat>(200)), "Unknown");
}
