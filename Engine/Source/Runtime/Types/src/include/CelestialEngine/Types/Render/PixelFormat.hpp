//
// Module: CelestialEngine/Engine/Source/Runtime/Types/Render
// File: PixelFormat.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-29
// Updated by: Catalin Chirosca
// Updated: 2026-12-11
//

#pragma once

#ifndef CE_TYPES_RENDER_PIXELFORMAT_HPP
#define CE_TYPES_RENDER_PIXELFORMAT_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <format>
#include <string_view>


namespace CE::Types {

/**
 * @enum PixelFormat
 * @brief Memory layout of a single texel in a texture or render target
 * @details Metal, DirectX 12 and Vulkan bake the format of every attachment into the compiled pipeline, so a
 *			pipeline is only valid for the render pass it was created against. That is why this type belongs in a
 *			pipeline descriptor rather than in a texture alone, even though OpenGL and DirectX 11 never ask for it.
 *
 *			Three-component 8-bit formats (an RGB8 with no alpha) are deliberately absent: they are an OpenGL-only
 *			convenience, and neither Metal nor DirectX can use one as a render target. Pad to RGBA8 instead
 */
enum class PixelFormat: u8 {
	None = 0, ///< No format specified

	// --- 8 bits per channel, normalized to [0, 1] in the shader ---
	R8Unorm, ///< single channel, masks and coverage
	RG8Unorm, ///< two channels
	RGBA8Unorm, ///< the portable color default
	RGBA8UnormSrgb, ///< as above, with the sRGB transfer function applied by the hardware
	BGRA8Unorm, ///< channel order preferred by CAMetalLayer and DXGI swap chains
	BGRA8UnormSrgb, ///< as above, sRGB

	// --- floating point, for HDR and intermediate targets ---
	R16Float,
	RG16Float,
	RGBA16Float, ///< the usual HDR render target
	R32Float,
	RG32Float,
	RGBA32Float,

	// --- packed ---
	RGB10A2Unorm, ///< 10 bits per color channel, 2 of alpha - wide-gamut presentation
	RG11B10Float, ///< no alpha, cheap HDR - half the footprint of RGBA16Float

	// --- depth and stencil ---
	Depth16Unorm,
	Depth32Float, ///< the depth default: no precision cliff, supported everywhere
	Depth24UnormStencil8, ///< OpenGL, Vulkan and DirectX have it; no Apple Silicon GPU does, so Metal never names it
	Depth32FloatStencil8, ///< the portable choice when a stencil buffer is needed

	// --- block-compressed: 4x4 texels in one block, sampled by the GPU as they are ---
	BC3RGBAUnorm, ///< 16 bytes a block: color at 4 bits a texel, alpha interpolated apart - what macOS's OpenGL reads
	BC3RGBAUnormSrgb, ///< as above, sRGB
	BC7RGBAUnorm, ///< 16 bytes a block, a mode chosen per block: the desktop's best 8-bit color format
	BC7RGBAUnormSrgb, ///< as above, sRGB
	ASTC4x4RGBAUnorm, ///< 16 bytes a block, like BC7: the format Apple Silicon GPUs sample natively
	ASTC4x4RGBAUnormSrgb, ///< as above, sRGB
};

/**
 * @struct TexelBlock
 * @brief The smallest piece of a format that is stored on its own: one texel for a plain format, a whole block of
 *		  texels for a compressed one
 * @details Every size in a texture is counted in blocks. A plain format is a 1x1 block, so the same arithmetic serves
 *			both kinds - and a level smaller than a block still takes a whole one: a 2x2 BC7 level is 16 bytes
 */
struct TexelBlock {
	u32 width = 1;
	u32 height = 1;
	u32 byteSize = 0; ///< 0 for PixelFormat::None
};

/**
 * @brief Checks whether a format can be used as a depth attachment
 * @param pixelFormat The PixelFormat to check
 * @return bool True for the Depth* formats, false otherwise
 */
CE_TYPES_API bool IsDepthFormat(PixelFormat pixelFormat);

/**
 * @brief Checks whether a format carries a stencil component alongside its depth
 * @param pixelFormat The PixelFormat to check
 * @return bool True for Depth24UnormStencil8 and Depth32FloatStencil8, false otherwise
 */
CE_TYPES_API bool HasStencil(PixelFormat pixelFormat);

/**
 * @brief Returns the size in bytes of one texel in the given format
 * @param pixelFormat The PixelFormat to measure
 * @return u32 Bytes per texel, or 0 for PixelFormat::None and for the block-compressed formats
 * @details A block-compressed format has no per-texel size: its texels only exist 16 at a time. Sizes of texture
 *			data go through GetTexelBlock, which answers for every format
 */
CE_TYPES_API u32 GetBytesPerPixel(PixelFormat pixelFormat);

/**
 * @brief Checks whether a format stores its texels in compressed blocks
 * @param pixelFormat The PixelFormat to check
 * @return bool True for the BC* and ASTC* formats, false otherwise
 * @details Such a texture is written whole by whoever encoded it: no GPU renders into one, and no backend can compute
 *			its mip levels - it would have to encode them
 */
CE_TYPES_API bool IsBlockCompressed(PixelFormat pixelFormat);

/**
 * @brief Gets the block a format is stored in
 * @param pixelFormat The PixelFormat to measure
 * @return TexelBlock 4x4 texels in 16 bytes for the BC* and ASTC4x4* formats, 1x1 texel of GetBytesPerPixel bytes otherwise
 */
CE_TYPES_API TexelBlock GetTexelBlock(PixelFormat pixelFormat);

/**
 * @brief Checks whether a format stores color through the sRGB curve
 * @param pixelFormat The PixelFormat to check
 * @return bool True for RGBA8UnormSrgb, BGRA8UnormSrgb and the BC*Srgb formats, false otherwise
 * @details The hardware decodes such a texel to a linear value when a shader reads it, encodes the value back when
 *			a pass writes it, and blends in between on the linear values. The bytes in memory are the same as the
 *			plain format's: only how they are read and written changes
 */
CE_TYPES_API bool IsSrgb(PixelFormat pixelFormat);

/**
 * @brief Gets the sRGB twin of a format: the same bytes, read and written through the sRGB curve
 * @param pixelFormat The format to convert
 * @return PixelFormat RGBA8UnormSrgb for RGBA8Unorm, BGRA8UnormSrgb for BGRA8Unorm, BC*Srgb for BC*, ASTC*Srgb for
 *			ASTC*, the format itself otherwise
 * @details Itself, not None, for a format with no twin: a float format already has the precision to hold linear
 *			values as they are, so it is the right answer for "the format to store linear color in" too
 */
CE_TYPES_API PixelFormat WithSrgb(PixelFormat pixelFormat);

/**
 * @brief Gets the plain twin of an sRGB format: the same bytes, read and written as they are
 * @param pixelFormat The format to convert
 * @return PixelFormat RGBA8Unorm for RGBA8UnormSrgb, BGRA8Unorm for BGRA8UnormSrgb, BC* for BC*Srgb, ASTC* for
 *			ASTC*Srgb, the format itself otherwise
 */
CE_TYPES_API PixelFormat WithoutSrgb(PixelFormat pixelFormat);

/**
 * @brief Names a PixelFormat, for fmt/spdlog and - through the formatter below - for std::format
 * @param pixelFormat The value to name
 * @return std::string_view The enumerator's name, or "Unknown" for a value outside the enum
 */
constexpr std::string_view format_as(const PixelFormat pixelFormat) {
	switch (pixelFormat) {
		case PixelFormat::None: return "None";
		case PixelFormat::R8Unorm: return "R8Unorm";
		case PixelFormat::RG8Unorm: return "RG8Unorm";
		case PixelFormat::RGBA8Unorm: return "RGBA8Unorm";
		case PixelFormat::RGBA8UnormSrgb: return "RGBA8UnormSrgb";
		case PixelFormat::BGRA8Unorm: return "BGRA8Unorm";
		case PixelFormat::BGRA8UnormSrgb: return "BGRA8UnormSrgb";
		case PixelFormat::R16Float: return "R16Float";
		case PixelFormat::RG16Float: return "RG16Float";
		case PixelFormat::RGBA16Float: return "RGBA16Float";
		case PixelFormat::R32Float: return "R32Float";
		case PixelFormat::RG32Float: return "RG32Float";
		case PixelFormat::RGBA32Float: return "RGBA32Float";
		case PixelFormat::RGB10A2Unorm: return "RGB10A2Unorm";
		case PixelFormat::RG11B10Float: return "RG11B10Float";
		case PixelFormat::Depth16Unorm: return "Depth16Unorm";
		case PixelFormat::Depth32Float: return "Depth32Float";
		case PixelFormat::Depth24UnormStencil8: return "Depth24UnormStencil8";
		case PixelFormat::Depth32FloatStencil8: return "Depth32FloatStencil8";
		case PixelFormat::BC3RGBAUnorm: return "BC3RGBAUnorm";
		case PixelFormat::BC3RGBAUnormSrgb: return "BC3RGBAUnormSrgb";
		case PixelFormat::BC7RGBAUnorm: return "BC7RGBAUnorm";
		case PixelFormat::BC7RGBAUnormSrgb: return "BC7RGBAUnormSrgb";
		case PixelFormat::ASTC4x4RGBAUnorm: return "ASTC4x4RGBAUnorm";
		case PixelFormat::ASTC4x4RGBAUnormSrgb: return "ASTC4x4RGBAUnormSrgb";
		default: return "Unknown";
	}
}

}

template <>
struct std::formatter<CE::Types::PixelFormat>: std::formatter<std::string_view> {
	/**
	 * @brief Formats the PixelFormat as format_as writes it
	 * @param value The value to format
	 * @param ctx The format context
	 * @return auto The output iterator past what was written
	 */
	auto format(const CE::Types::PixelFormat value, std::format_context& ctx) const {
		return std::formatter<std::string_view>::format(format_as(value), ctx);
	}
};

#endif //CE_TYPES_RENDER_PIXELFORMAT_HPP
