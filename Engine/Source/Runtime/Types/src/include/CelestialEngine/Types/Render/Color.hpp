//
// Module: CelestialEngine/Engine/Source/Runtime/Types/Render
// File: Color.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-01
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_TYPES_RENDER_COLOR_HPP
#define CE_TYPES_RENDER_COLOR_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"
#include "CelestialEngine/Types/Math/Glm.hpp"

#include <format>
#include <string_view>


namespace CE::Types {

/**
 * @enum ColorSpace
 * @brief What the numbers of an image mean: light through the sRGB curve, or light as it is
 * @details A file does not say it reliably, so whoever loads an image does. Colour that people paint or photograph
 *			is sRGB; data that only looks like an image - normals, roughness, masks - is Linear, and decoding it as
 *			sRGB would bend values that are not light at all
 */
enum class ColorSpace: u8 {
	Srgb, ///< Colour authored on a screen: photos, albedo, UI - decoded to linear when sampled
	Linear, ///< Numbers that are not colour, or colour already linear - read as they are
};

/**
 * @brief Decodes one sRGB channel to linear light (IEC 61966-2-1)
 * @param value The encoded channel, in [0, 1]
 * @return f32 The linear value: 0 and 1 stay put, 0.5 becomes about 0.214
 * @details A straight segment near black and a 2.4 power above it, joined at 0.04045. Not a plain 2.2 power: the two
 *			differ by up to a few levels in the darks, which is where banding shows first
 */
CE_TYPES_API f32 SrgbToLinear(f32 value);

/**
 * @brief Encodes one linear channel through the sRGB curve, the inverse of SrgbToLinear
 * @param value The linear channel, in [0, 1]
 * @return f32 The encoded value: 0 and 1 stay put, about 0.214 becomes 0.5
 */
CE_TYPES_API f32 LinearToSrgb(f32 value);

/**
 * @brief Decodes an sRGB colour to linear, channel by channel; alpha is not a colour and is left as it is
 */
CE_TYPES_API glm::vec4 SrgbToLinear(glm::vec4 color);

/**
 * @brief Encodes a linear colour through the sRGB curve, channel by channel; alpha is left as it is
 */
CE_TYPES_API glm::vec4 LinearToSrgb(glm::vec4 color);

/**
 * @brief The name of a color space, for std::format and the logs
 * @param colorSpace The color space
 * @return std::string_view Its name
 */
constexpr std::string_view format_as(const ColorSpace colorSpace) {
	switch (colorSpace) {
		case ColorSpace::Srgb: return "Srgb";
		case ColorSpace::Linear: return "Linear";
	}
	return "Invalid"; // Only a value cast from outside the enum gets here
}

}

template <>
struct std::formatter<CE::Types::ColorSpace>: std::formatter<std::string_view> {
	/**
	 * @brief Formats the ColorSpace as format_as writes it
	 * @param value The value to format
	 * @param ctx The format context
	 * @return auto The output iterator past what was written
	 */
	auto format(const CE::Types::ColorSpace value, std::format_context& ctx) const {
		return std::formatter<std::string_view>::format(format_as(value), ctx);
	}
};

#endif //CE_TYPES_RENDER_COLOR_HPP
