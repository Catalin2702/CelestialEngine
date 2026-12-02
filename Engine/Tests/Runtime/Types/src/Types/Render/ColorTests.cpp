//
// Module: CelestialEngine/Engine/Tests/Runtime/Types/Render
// File: ColorTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include <CelestialEngine/Types/Render/Color.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <format>

using namespace CE::Types;

namespace {

/**
 * @brief Test fixture for the sRGB transfer functions and the ColorSpace enum
 */
class ColorTest: public ::testing::Test {};

/// Tolerance for values computed with std::pow: far below the 1/255 that one level of an 8-bit channel is worth.
constexpr float Tolerance = 1e-5f;

}

// ============================================================================
// Transfer Function Tests
// ============================================================================

/**
 * @brief Test that black and white are the same in both encodings
 * @details The curve only redistributes the values in between: an sRGB pipeline that changed 0 or 1 would be wrong at
 *			once, with no subtle case needed to show it.
 */
TEST_F(ColorTest, EndPoints_AreFixed) {
	EXPECT_NEAR(SrgbToLinear(0.0f), 0.0f, Tolerance);
	EXPECT_NEAR(SrgbToLinear(1.0f), 1.0f, Tolerance);
	EXPECT_NEAR(LinearToSrgb(0.0f), 0.0f, Tolerance);
	EXPECT_NEAR(LinearToSrgb(1.0f), 1.0f, Tolerance);
}

/**
 * @brief Test the values that show what the curve is for
 * @details Mid-grey on screen (0.5) is only about 21% of the light of white; half of white's light (0.5 linear) is
 *			0.735 on screen. Shading on the encoded values is wrong by exactly this much.
 */
TEST_F(ColorTest, MidGrey_IsAFifthOfTheLight) {
	EXPECT_NEAR(SrgbToLinear(0.5f), 0.21404f, 1e-4f);
	EXPECT_NEAR(LinearToSrgb(0.5f), 0.73536f, 1e-4f);
}

/**
 * @brief Test the linear segment near black, which a plain power curve would not have
 * @details Below 0.04045 the decode is a straight division by 12.92. A 2.2 power there would give 0.0000... and make
 *			the darkest levels indistinguishable.
 */
TEST_F(ColorTest, NearBlack_IsTheLinearSegment) {
	EXPECT_NEAR(SrgbToLinear(0.04f), 0.04f / 12.92f, Tolerance);
	EXPECT_NEAR(LinearToSrgb(0.003f), 0.003f * 12.92f, Tolerance);
}

/**
 * @brief Test that the two pieces of each curve meet: no jump where the segment hands over to the power
 */
TEST_F(ColorTest, Pieces_AreContinuous) {
	EXPECT_NEAR(SrgbToLinear(0.04045f), SrgbToLinear(0.04046f), 1e-5f);
	EXPECT_NEAR(LinearToSrgb(0.0031308f), LinearToSrgb(0.0031309f), 1e-5f);
}

/**
 * @brief Test that every 8-bit level survives a decode and an encode unchanged
 * @details It is what the composite does to every pixel the ImGui overlay wrote: the sRGB scene target hands back the
 *			decoded value, the shader encodes it again, and the swapchain rounds it to 8 bits. Any level that came back
 *			different would shift the UI's colours.
 */
TEST_F(ColorTest, EveryByte_SurvivesTheRoundTrip) {
	for (int level = 0; level <= 255; ++level) {
		const float encoded = static_cast<float>(level) / 255.0f;
		const float roundTrip = LinearToSrgb(SrgbToLinear(encoded));
		EXPECT_EQ(static_cast<int>(std::lround(roundTrip * 255.0f)), level) << "level " << level;
	}
}

/**
 * @brief Test that the decode never goes down: a brighter value on screen is always more light
 */
TEST_F(ColorTest, SrgbToLinear_IsIncreasing) {
	float previous = SrgbToLinear(0.0f);
	for (int level = 1; level <= 255; ++level) {
		const float current = SrgbToLinear(static_cast<float>(level) / 255.0f);
		EXPECT_GT(current, previous) << "level " << level;
		previous = current;
	}
}

/**
 * @brief Test that a colour is converted channel by channel and its alpha is left alone
 * @details Alpha is coverage, not light: decoding it would make a half-transparent edge far more transparent.
 */
TEST_F(ColorTest, Vec4_ConvertsColourAndKeepsAlpha) {
	const glm::vec4 decoded = SrgbToLinear(glm::vec4{0.5f, 1.0f, 0.0f, 0.5f});
	EXPECT_NEAR(decoded.r, SrgbToLinear(0.5f), Tolerance);
	EXPECT_NEAR(decoded.g, 1.0f, Tolerance);
	EXPECT_NEAR(decoded.b, 0.0f, Tolerance);
	EXPECT_EQ(decoded.a, 0.5f);

	const glm::vec4 encoded = LinearToSrgb(decoded);
	EXPECT_NEAR(encoded.r, 0.5f, Tolerance);
	EXPECT_EQ(encoded.a, 0.5f);
}

// ============================================================================
// Naming Tests
// ============================================================================

/**
 * @brief Test that a colour space names itself, through format_as and std::format
 */
TEST_F(ColorTest, ColorSpace_FormatsByName) {
	EXPECT_EQ(format_as(ColorSpace::Srgb), "Srgb");
	EXPECT_EQ(format_as(ColorSpace::Linear), "Linear");
	EXPECT_EQ(std::format("{}", ColorSpace::Srgb), "Srgb");
	EXPECT_EQ(format_as(static_cast<ColorSpace>(200)), "Invalid");
}
