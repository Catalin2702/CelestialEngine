//
// Module: CelestialEngine/Engine/Source/Runtime/Types/Render
// File: BlendFactor.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-29
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_TYPES_RENDER_BLENDFACTOR_HPP
#define CE_TYPES_RENDER_BLENDFACTOR_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <format>
#include <string_view>


namespace CE::Types {

/**
 * @enum BlendFactor
 * @brief Coefficient a colour is multiplied by before the two sides of a blend are combined
 * @details The blend equation is `result = (source * srcFactor) op (destination * dstFactor)`, and a BlendFactor
 *			names one of those two coefficients. Deliberately NOT a set of flags: the factors are mutually
 *			exclusive choices, so combining them with `|` would produce a value no API can honour.
 *
 *			The listed set is the intersection of OpenGL, DirectX 11/12, Vulkan and Metal - every entry maps to a
 *			real constant in all five. The blend colour the Constant* factors refer to is set per render pass, not
 *			per pipeline, in every API that supports it
 */
enum class BlendFactor: u8 {
	Zero,      ///< 0 - the term is dropped entirely
	One,      ///< 1 - the term is taken as-is

	SrcColor,     ///< the incoming fragment's RGB
	OneMinusSrcColor,   ///< 1 - the incoming fragment's RGB
	DstColor,     ///< the RGB already in the render target
	OneMinusDstColor,   ///< 1 - the RGB already in the render target

	SrcAlpha,     ///< the incoming fragment's alpha - the source side of ordinary alpha blending
	OneMinusSrcAlpha,   ///< 1 - the incoming fragment's alpha - the destination side of the same
	DstAlpha,     ///< the alpha already in the render target
	OneMinusDstAlpha,   ///< 1 - the alpha already in the render target

	ConstantColor,    ///< the RGB of the blend constant set on the encoder
	OneMinusConstantColor,  ///< 1 - the RGB of the blend constant
	ConstantAlpha,    ///< the alpha of the blend constant
	OneMinusConstantAlpha,  ///< 1 - the alpha of the blend constant

	/// min(srcAlpha, 1 - dstAlpha), replicated across RGB and forced to 1 for alpha. Used by order-independent
	/// transparency schemes; valid as a source factor only, every API rejects it on the destination side
	SrcAlphaSaturated,
};

/**
 * @brief Checks whether a blend factor is legal on the destination side of the blend equation
 * @param blendFactor The BlendFactor to check
 * @return bool False only for SrcAlphaSaturated, true otherwise
 * @details Worth asserting on when a BlendState is built, because the failure is otherwise reported by the
 *			driver at pipeline creation - and only on the backends that bother to validate it
 */
CE_TYPES_API bool IsValidDestinationFactor(BlendFactor blendFactor);

/**
 * @brief Names a BlendFactor, for fmt/spdlog and - through the formatter below - for std::format
 * @param blendFactor The value to name
 * @return std::string_view The enumerator's name, or "Unknown" for a value outside the enum
 */
constexpr std::string_view format_as(const BlendFactor blendFactor) {
	switch (blendFactor) {
		case BlendFactor::Zero: return "Zero";
		case BlendFactor::One: return "One";
		case BlendFactor::SrcColor: return "SrcColor";
		case BlendFactor::OneMinusSrcColor: return "OneMinusSrcColor";
		case BlendFactor::DstColor: return "DstColor";
		case BlendFactor::OneMinusDstColor: return "OneMinusDstColor";
		case BlendFactor::SrcAlpha: return "SrcAlpha";
		case BlendFactor::OneMinusSrcAlpha: return "OneMinusSrcAlpha";
		case BlendFactor::DstAlpha: return "DstAlpha";
		case BlendFactor::OneMinusDstAlpha: return "OneMinusDstAlpha";
		case BlendFactor::ConstantColor: return "ConstantColor";
		case BlendFactor::OneMinusConstantColor: return "OneMinusConstantColor";
		case BlendFactor::ConstantAlpha: return "ConstantAlpha";
		case BlendFactor::OneMinusConstantAlpha: return "OneMinusConstantAlpha";
		case BlendFactor::SrcAlphaSaturated: return "SrcAlphaSaturated";
		default: return "Unknown";
	}
}

}

template <>
struct std::formatter<CE::Types::BlendFactor>: std::formatter<std::string_view> {
	/**
	 * @brief Formats the BlendFactor as format_as writes it
	 * @param value The value to format
	 * @param ctx The format context
	 * @return auto The output iterator past what was written
	 */
	auto format(const CE::Types::BlendFactor value, std::format_context& ctx) const {
		return std::formatter<std::string_view>::format(format_as(value), ctx);
	}
};

#endif //CE_TYPES_RENDER_BLENDFACTOR_HPP
