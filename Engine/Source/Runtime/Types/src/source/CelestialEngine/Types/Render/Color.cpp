//
// Module: CelestialEngine/Engine/Source/Runtime/Types/Render
// File: Color.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-01
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/Types/Render/Color.hpp"

#include <cmath>


namespace CE::Types {

f32 SrgbToLinear(const f32 value) {
	// The linear segment keeps the curve's slope finite at black, where a pure power would be vertical.
	if (value <= 0.04045_f32)
		return value / 12.92_f32;

	return std::pow((value + 0.055_f32) / 1.055_f32, 2.4_f32);
}

f32 LinearToSrgb(const f32 value) {
	if (value <= 0.0031308_f32)
		return value * 12.92_f32;

	return 1.055_f32 * std::pow(value, 1.0_f32 / 2.4_f32) - 0.055_f32;

}

glm::vec4 SrgbToLinear(const glm::vec4 color) {
	return {
		SrgbToLinear(color.r),
		SrgbToLinear(color.g),
		SrgbToLinear(color.b),
		color.a
	};
}

glm::vec4 LinearToSrgb(const glm::vec4 color) {
	return {
		LinearToSrgb(color.r),
		LinearToSrgb(color.g),
		LinearToSrgb(color.b),
		color.a
	};
}

}
