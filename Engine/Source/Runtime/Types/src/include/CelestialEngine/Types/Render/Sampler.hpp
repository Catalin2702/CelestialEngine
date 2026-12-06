//
// Module: CelestialEngine/Engine/Source/Runtime/Types/Render
// File: Sampler.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-27
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_TYPES_RENDER_SAMPLER_HPP
#define CE_TYPES_RENDER_SAMPLER_HPP

#include "CelestialEngine/Types/Var/Vars.hpp"

#include <format>
#include <string_view>


namespace CE::Types {

/**
 * @enum FilterMode
 * @brief How a sample between texel centres is computed
 * @details The same two choices for magnification (a texel covers several pixels) and minification (a pixel covers
 *			several texels), inside one mip level. Choosing between levels is the third axis, MipFilter
 */
enum class FilterMode: u8 {
	Nearest, ///< The closest texel, unblended - hard edges, pixel art
	Linear, ///< The four closest texels, weighted by distance - smooth, the default
};

/**
 * @enum AddressMode
 * @brief What a coordinate outside [0, 1] reads
 * @details Only the modes every backend has. Metal's ClampToZero and border colours have no OpenGL 4.1 equivalent
 *			for every format, so they stay out until a backend needs them
 */
enum class AddressMode: u8 {
	ClampToEdge, ///< The edge texel, repeated outwards - the right choice for a single image on a quad
	Repeat, ///< The image tiled - floors, walls
	MirrorRepeat, ///< Tiled, every other copy mirrored - hides the seam of a texture that does not tile
};

/**
 * @enum MipFilter
 * @brief How the mip level a sample reads is chosen
 * @details Only consulted while minifying, and only on a texture with more than one level: on a single-level texture
 *			every choice reads level 0, which is why Linear can be the default without breaking the textures that have
 *			no chain
 */
enum class MipFilter: u8 {
	None, ///< Level 0 only, whatever the minification - the texture's mip chain is ignored
	Nearest, ///< The closest level - cheap, but the switch from one level to the next shows as a line
	Linear, ///< The two closest levels, blended - trilinear filtering together with Linear min/mag, the default
};

/**
 * @brief The name of a filter mode, for std::format and the logs
 * @param filterMode The filter mode
 * @return std::string_view Its name
 */
constexpr std::string_view format_as(const FilterMode filterMode) {
	switch (filterMode) {
		case FilterMode::Nearest: return "Nearest";
		case FilterMode::Linear: return "Linear";
	}
	return "Invalid"; // Only a value cast from outside the enum gets here
}

/**
 * @brief The name of an address mode, for std::format and the logs
 * @param addressMode The address mode
 * @return std::string_view Its name
 */
constexpr std::string_view format_as(const AddressMode addressMode) {
	switch (addressMode) {
		case AddressMode::ClampToEdge: return "ClampToEdge";
		case AddressMode::Repeat: return "Repeat";
		case AddressMode::MirrorRepeat: return "MirrorRepeat";
	}
	return "Invalid"; // Only a value cast from outside the enum gets here
}

/**
 * @brief The name of a mip filter, for std::format and the logs
 * @param mipFilter The mip filter
 * @return std::string_view Its name
 */
constexpr std::string_view format_as(const MipFilter mipFilter) {
	switch (mipFilter) {
		case MipFilter::None: return "None";
		case MipFilter::Nearest: return "Nearest";
		case MipFilter::Linear: return "Linear";
	}
	return "Invalid"; // Only a value cast from outside the enum gets here
}

}

template <>
struct std::formatter<CE::Types::FilterMode>: std::formatter<std::string_view> {
	/**
	 * @brief Formats the FilterMode as format_as writes it
	 * @param value The value to format
	 * @param ctx The format context
	 * @return auto The output iterator past what was written
	 */
	auto format(const CE::Types::FilterMode value, std::format_context& ctx) const {
		return std::formatter<std::string_view>::format(format_as(value), ctx);
	}
};

template <>
struct std::formatter<CE::Types::AddressMode>: std::formatter<std::string_view> {
	/**
	 * @brief Formats the AddressMode as format_as writes it
	 * @param value The value to format
	 * @param ctx The format context
	 * @return auto The output iterator past what was written
	 */
	auto format(const CE::Types::AddressMode value, std::format_context& ctx) const {
		return std::formatter<std::string_view>::format(format_as(value), ctx);
	}
};

template <>
struct std::formatter<CE::Types::MipFilter>: std::formatter<std::string_view> {
	/**
	 * @brief Formats the MipFilter as format_as writes it
	 * @param value The value to format
	 * @param ctx The format context
	 * @return auto The output iterator past what was written
	 */
	auto format(const CE::Types::MipFilter value, std::format_context& ctx) const {
		return std::formatter<std::string_view>::format(format_as(value), ctx);
	}
};

#endif //CE_TYPES_RENDER_SAMPLER_HPP
