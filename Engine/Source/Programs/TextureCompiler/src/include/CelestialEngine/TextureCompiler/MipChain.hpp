//
// Module: CelestialEngine/Engine/Source/Programs/TextureCompiler
// File: MipChain.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#pragma once

#ifndef CE_TEXTURECOMPILER_MIPCHAIN_HPP
#define CE_TEXTURECOMPILER_MIPCHAIN_HPP

#include "CelestialEngine/Types/Var/Vars.hpp"

#include <cstddef>
#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <vector>


namespace CE::TextureCompiler {

/**
 * @enum ColorSpace
 * @brief What the numbers of a source image mean, which decides how its smaller levels are averaged
 * @details The tool's own copy of Types::ColorSpace: a build-time program links no engine dylib (see CMakeLists.txt)
 */
enum class ColorSpace: u8 {
	Srgb, ///< colour, store through the sRGB curve: averaged as light, once decoded to linear
	Linear, ///< data - normals, masks, roughness - averaged as the numbers they are
};

/**
 * @struct MipLevel
 * @brief One level of a texture: RGBA8 texels, rows top to bottom, tightly packed - TextureDescriptor's layout
 */
struct MipLevel {
	u32 width = 0;
	u32 height = 0;
	std::vector<std::byte> texels{};
};

/**
 * @brief Decodes a PNG, JPEG, TGA or BMP file into RGBA8 texels
 * @param path The file, a real path on disk: the tool runs during the build, before any virtual file system exists
 * @return MipLevel The image as level 0, or the decoder's reason when the file is missing or is not an image
 */
[[nodiscard]] std::expected<MipLevel, std::string> LoadSourceImage(const std::filesystem::path& path);

/**
 * @brief Computes the whole mip chain of an image: level 0, then halved until 1x1
 * @param level0 The full-size image
 * @param colorSpace Whether the texels are colour (averaged in linear light) or data (averaged as they are)
 * @param threadCount How many threads compute the levels, the calling one included: 0 for one per core. Never more
 *			than there are levels to compute; 1 computes them all on the calling thread, starting none
 * @return std::vector<MipLevel> Every level, level 0 first, or the reason a level could not be computed - the first
 *			failing level in level order, whichever thread reached it first
 * @details Each level is resized from level 0 itself, not from the level above it: a filter applied to an already
 *			filtered image blurs twice, and the error grows with every level of the chain. It also makes the levels
 *			independent of one another, so they are computed in parallel, each thread taking the next level nobody has
 *			taken yet. It pays off on large images (4K and more); with many small textures the build already runs one
 *			compiler per texture at once
 */
[[nodiscard]] std::expected<std::vector<MipLevel>, std::string> BuildMipChain(const MipLevel& level0, ColorSpace colorSpace, u32 threadCount);

}

#endif //CE_TEXTURECOMPILER_MIPCHAIN_HPP
