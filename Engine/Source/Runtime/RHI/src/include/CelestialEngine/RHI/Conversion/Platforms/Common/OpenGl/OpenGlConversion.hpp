//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Conversion/Platforms/Common/OpenGl
// File: OpenGlConversion.hpp
// Created by: Catalin Chirosca
// Created: 2026-03-24
// Updated by: Catalin Chirosca
// Updated: 2026-12-09
//

#pragma once

#ifndef CE_RHI_CONVERSION_OPENGLCONVERSION_HPP
#define CE_RHI_CONVERSION_OPENGLCONVERSION_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"
#include "CelestialEngine/Types/Render/Render.hpp"

#include <format>
#include <string>
#include <string_view>


// Temporarily in Core: these tables belong to the RHI backends, and move with them when the RHI becomes a module of
// its own. They were in Types, which must not know any graphics API
namespace CE::RHI {

inline constexpr u32 OPENGL_FRAGMENT_CONSTANTS_FIRST_BINDING = Types::MAX_CONSTANT_SLOTS;

inline constexpr u32 OPENGL_UNIFORM_BUFFER_BINDINGS = 2 * Types::MAX_CONSTANT_SLOTS;

/**
 * @brief Bit flags for the OpenGL framebuffer attachments that can be cleared
 * @details Values mirror the corresponding GL_*_BUFFER_BIT constants so they can be passed to glClear directly
 */
enum class BufferBit: u16 {
	None = 0,    ///< No buffer, the empty mask
	Color = 0x00004000,  ///< GL_COLOR_BUFFER_BIT
	Depth = 0x00000100,  ///< GL_DEPTH_BUFFER_BIT
	Stencil = 0x00000400, ///< GL_STENCIL_BUFFER_BIT
};

/**
 * @brief Converts a BufferBit flag to its underlying integer value (the GL bitmask)
 */
CE_RHI_API int ToInt(BufferBit bit);

/**
 * @brief The bits set in both
 * @param x The first set
 * @param y The second set
 * @return BufferBit Their intersection
 */
constexpr BufferBit operator & (BufferBit x, BufferBit y) {
	return static_cast<BufferBit>(static_cast<u32>(x) & static_cast<u32>(y));
}

/**
 * @brief The bits set in either
 * @param x The first set
 * @param y The second set
 * @return BufferBit Their union
 */
constexpr BufferBit operator | (BufferBit x, BufferBit y) {
	return static_cast<BufferBit>(static_cast<u32>(x) | static_cast<u32>(y));
}

/**
 * @brief The bits set in exactly one
 * @param x The first set
 * @param y The second set
 * @return BufferBit Their symmetric difference
 */
constexpr BufferBit operator ^ (BufferBit x, BufferBit y) {
	return static_cast<BufferBit>(static_cast<u32>(x) ^ static_cast<u32>(y));
}

struct GlFormat {
	i32 internalFormat;
	u32 format;
	u32 type;
};

/**
 * @brief The GL internal format, format and type of a pixel format
 * @param pixelFormat The engine's pixel format
 * @return GlFormat The three values glTexImage2D takes; for a block-compressed format only the internal format,
 *		   which is all glCompressedTexImage2D takes, with format and type 0
 */
[[nodiscard]] CE_RHI_API GlFormat ToOpenGl(Types::PixelFormat pixelFormat);

/**
 * @brief The GL blend factor
 * @param blendFactor The engine's blend factor
 * @return u32 The GLenum
 */
CE_RHI_API u32 ToOpenGl(Types::BlendFactor blendFactor);

/**
 * @brief The GL compare function
 * @param compareFunc The engine's compare function
 * @return u32 The GLenum
 */
CE_RHI_API u32 ToOpenGl(Types::CompareFunc compareFunc);

/**
 * @brief Converts a CullMode to the face constant glCullFace expects
 * @return u32 GL_FRONT or GL_BACK; GL_BACK for None, which has no face of its own
 * @details CullMode::None is not a face but the absence of culling: the caller must glDisable(GL_CULL_FACE) for it
 *			rather than pass the returned value on
 */
CE_RHI_API u32 ToOpenGl(Types::CullMode cullMode);

/**
 * @brief Converts a FrontFace to the winding constant glFrontFace expects
 */
CE_RHI_API u32 ToOpenGl(Types::FrontFace frontFace);

/**
 * @brief Converts a PrimitiveTopology to the mode constant the glDraw* calls expect
 * @details Unlike the rest of the pipeline state, topology is not something OpenGL stores: it is an argument of every
 *			draw call, so the pipeline only exposes it and the command encoder passes it on
 */
CE_RHI_API u32 ToOpenGl(Types::PrimitiveTopology topology);

/**
 * @brief Converts a FilterMode to the value glSamplerParameteri takes for GL_TEXTURE_MIN_FILTER / MAG_FILTER
 * @details Never a *_MIPMAP_* value: the engine's textures have one level, and a mipmapped filter on them samples black
 */
CE_RHI_API u32 ToOpenGl(Types::FilterMode filterMode);

/**
 * @brief Converts an AddressMode to the value glSamplerParameteri takes for GL_TEXTURE_WRAP_S / WRAP_T
 */
CE_RHI_API u32 ToOpenGl(Types::AddressMode addressMode);

/**
 * @brief Converts a minification filter and a mip filter to the one value GL_TEXTURE_MIN_FILTER takes
 * @details GL folds the two into a single enum (GL_LINEAR_MIPMAP_LINEAR is linear inside a level, linear between
 *			levels), where Metal keeps them apart. MipFilter::None is the plain GL_NEAREST / GL_LINEAR
 */
CE_RHI_API u32 ToOpenGlMinFilter(Types::FilterMode minFilter, Types::MipFilter mipFilter);

/**
 * @brief Converts a ShaderType enum value to the corresponding OpenGL shader type constant
 * @param type The ShaderType to convert
 * @return int The OpenGL shader type constant corresponding to the given ShaderType, or -1 if the ShaderType is unknown or unsupported
 * @details This function maps the ShaderType enum values to their corresponding OpenGL shader type constants (e.g., GL_VERTEX_SHADER, GL_FRAGMENT_SHADER). This is essential for compiling and using shaders in an OpenGL context. If the provided ShaderType does not have a corresponding OpenGL constant, the function returns -1 to indicate an error
 */
CE_RHI_API int ToOpenGlShaderType(Types::ShaderType type);

/**
 * @brief Names the bits set in a BufferBit mask, for fmt/spdlog and - through the formatter below - for std::format
 * @param bufferBit The mask to name
 * @return std::string A '|'-separated list of the bits set, or "None" when no known bit is
 * @details Returns an owning string, unlike the other enums here: a mask is a set, so "Color|Depth" has to be built
 *			rather than looked up. The temporary lives to the end of the full expression that formats it, which is
 *			all the formatter below needs
 */
inline std::string format_as(const BufferBit bufferBit) {
	std::string name;

	const auto append = [&name](const BufferBit bit, const char* text) {
		if (static_cast<u32>(bit) == 0)
			return;
		if (not name.empty())
			name += '|';
		name += text;
	};

	append(bufferBit & BufferBit::Color, "Color");
	append(bufferBit & BufferBit::Depth, "Depth");
	append(bufferBit & BufferBit::Stencil, "Stencil");

	return name.empty() ? "None" : name;
}

}

template <>
struct std::formatter<CE::RHI::BufferBit>: std::formatter<std::string_view> {
	/**
	 * @brief Formats the BufferBit as format_as writes it
	 * @param value The value to format
	 * @param ctx The format context
	 * @return auto The output iterator past what was written
	 */
	auto format(const CE::RHI::BufferBit value, std::format_context& ctx) const {
		return std::formatter<std::string_view>::format(format_as(value), ctx);
	}
};

#endif //CE_RHI_CONVERSION_OPENGLCONVERSION_HPP
