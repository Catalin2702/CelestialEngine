//
// Module: CelestialEngine/Engine/Source/Programs/TextureCompiler
// File: Ktx2Writer.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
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
 * @brief Writes a mip chain to a KTX 2.0 file, every level as the GPU will hold it
 * @param path The file to write, replaced if it exists; its folders are created
 * @param levels The chain, level 0 first, every level RGBA8
 * @param colorSpace Srgb writes VK_FORMAT_R8G8B8A8_SRGB, Linear VK_FORMAT_R8G8B8A8_UNORM
 * @return The reason, when the file cannot be built or written
 * @details No supercompression: the engine copies each level from the file into a texture as it is, and a level
 *			compressed with zstd would have to be inflated on the CPU first
 */
[[nodiscard]] std::expected<void, std::string> WriteKtx2(const std::filesystem::path& path, std::span<const MipLevel> levels, ColorSpace colorSpace);

}

#endif //CE_TEXTURECOMPILER_KTX2WRITER_HPP
