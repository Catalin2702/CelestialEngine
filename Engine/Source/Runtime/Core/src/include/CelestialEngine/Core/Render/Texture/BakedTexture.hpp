//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Texture
// File: BakedTexture.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#pragma once

#ifndef CE_CORE_RENDER_TEXTURE_BAKEDTEXTURE_HPP
#define CE_CORE_RENDER_TEXTURE_BAKEDTEXTURE_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>


namespace CE::Core {

/**
 * @struct BakedTexture
 * @brief A texture CE_TextureCompiler baked at build time: every mip level, already in the format the GPU samples
 * @details Image's counterpart for files that need no decoding. The levels come out of the file as they are, so the
 *			texture is uploaded with MipSource::InitialData and the GPU computes nothing at load time. Knows no
 *			backend, like Image: the device copies the levels once and the struct can be dropped right after
 */
struct CE_CORE_API BakedTexture {
	u32 width = 0;
	u32 height = 0;
	u32 mipLevelCount = 0;
	Types::PixelFormat format = Types::PixelFormat::None;

	/// Every level, level 0 first, each tightly packed right after the one above it: TextureDescriptor::initialData
	/// with MipSource::InitialData
	std::vector<std::byte> levels{};

	/**
	 * @brief Reads a KTX 2.0 file already in memory
	 * @param bytes The whole file, as FileSystem::ReadBytes or an asynchronous read hands it over
	 * @param name What the bytes are, for the log when they cannot be read - usually the path they came from
	 * @return std::optional<BakedTexture> The texture, or nothing when the bytes are not a texture the engine can use
	 * @details Only what CE_TextureCompiler writes is accepted: one 2D image (no array, no cube, no depth), every level
	 *			present, no supercompression, RGBA8 or RGBA8 sRGB. Anything else is a file from another tool or a
	 *			damaged one, and is refused - logged here, with the reason - rather than guessed at
	 */
	[[nodiscard]] static std::optional<BakedTexture> Parse(std::span<const std::byte> bytes, std::string_view name);
};

}

#endif //CE_CORE_RENDER_TEXTURE_BAKEDTEXTURE_HPP
