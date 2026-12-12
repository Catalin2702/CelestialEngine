//
// Module: CelestialEngine/Engine/Source/Programs/TextureCompiler
// File: Ktx2Writer.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#pragma once

#ifndef CE_TEXTURECOMPILER_KTX2WRITER_HPP
#define CE_TEXTURECOMPILER_KTX2WRITER_HPP

#include "MipChain.hpp"

#include <expected>
#include <filesystem>
#include <span>
#include <string>


namespace CE::TextureCompiler {

/**
 * @enum Encoding
 * @brief How the levels are stored in the file
 */
enum class Encoding: u8 {
	Uastc, ///< Basis Universal UASTC, then zstd: one file for every GPU, turned into BC7, BC3 or RGBA8 when loaded
	Raw, ///< RGBA8 as it is, no supercompression: four times the memory, but exact - for a texture that must not change
	Astc, ///< UASTC transcoded here to ASTC 4x4, no supercompression: Apple GPUs read the file as it is, nothing done on load
	Bc7, ///< UASTC transcoded here to BC7, no supercompression: the same for the desktop GPUs that sample BC
};

/**
 * @brief Writes a mip chain to a KTX 2.0 file
 * @param path The file to write, replaced if it exists; its folders are created
 * @param levels The chain, level 0 first, every level RGBA8
 * @param colorSpace Srgb marks the texels as sRGB colour, Linear as data. Raw writes it as the format
 *			(VK_FORMAT_R8G8B8A8_SRGB or _UNORM), Uastc in the data format descriptor, the format being UNDEFINED until
 *			the file is transcoded
 * @param encoding Uastc, Raw, Astc or Bc7
 * @return The reason, when the file cannot be built, encoded or written
 * @details UASTC is encoded from the RGBA8 levels, on every core, then each level is compressed with zstd: UASTC blocks
 *			are 16 bytes like BC7 ones, and zstd brings them close to the size of a PNG. The loader inflates and
 *			transcodes them on a worker (Core::BakedTexture), which costs a fraction of what encoding did here.
 *
 *			Astc and Bc7 make the same UASTC and transcode it here, the step a loader would take: the texels are the
 *			ones the UASTC file becomes on such a GPU, already in its format. No zstd: an inflate is CPU work, and the
 *			point of these files is that the levels go from the disk to the texture untouched (MTLIOCommandQueue)
 */
[[nodiscard]] std::expected<void, std::string> WriteKtx2(const std::filesystem::path& path, std::span<const MipLevel> levels, ColorSpace colorSpace, Encoding encoding);

}

#endif //CE_TEXTURECOMPILER_KTX2WRITER_HPP
