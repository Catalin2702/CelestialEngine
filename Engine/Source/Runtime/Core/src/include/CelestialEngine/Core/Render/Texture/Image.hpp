//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Texture
// File: Image.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-23
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#pragma once

#ifndef CE_CORE_RENDER_TEXTURE_IMAGE_HPP
#define CE_CORE_RENDER_TEXTURE_IMAGE_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>


namespace CE::Core {

/**
 * @struct Image
 * @brief Decoded texels in CPU memory, ready to become a texture's initial data
 * @details Rows top to bottom, tightly packed, in the format it names - which is what TextureDescriptor::initialData
 *			expects, so an image goes to the GPU with no conversion in between. It is not a texture and knows no
 *			backend: the device copies it once at creation, and the image can be dropped right after.
 */
struct CE_CORE_API Image {
	u32 width = 0;
	u32 height = 0;
	Types::PixelFormat format = Types::PixelFormat::None;

	std::vector<std::byte> pixels{};

	/**
	 * @brief Decodes a PNG, JPEG, TGA or BMP file into RGBA8 texels
	 * @param path Virtual path of the file, e.g. "resources://Textures/Logo.png"
	 * @param colorSpace What the file's numbers mean: Srgb for colour (the image becomes RGBA8UnormSrgb, decoded to
	 *		  linear when sampled), Linear for data such as normals and masks (RGBA8Unorm, read as stored)
	 * @return std::optional<Image> The decoded image, or nothing when the file is missing or is not an image
	 * @details Always four channels, whatever the file stores: the engine has no three-channel format (see
	 *			PixelFormat), and one format for every image keeps the upload path free of conversions. A failure is
	 *			logged here, with the decoder's own reason, and is not fatal: the caller decides what to draw instead.
	 *
	 *			The colour space has no default: a PNG can hold a photo or a normal map, and the bytes are identical
	 *			in kind. Only the caller knows which one it asked for.
	 */
	[[nodiscard]] static std::optional<Image> Load(std::string_view path, Types::ColorSpace colorSpace);

	/**
	 * @brief Decodes an image file already in memory: Load without the reading
	 * @param bytes The whole file, as FileSystem::ReadBytes or an asynchronous read hands it over
	 * @param colorSpace As for Load
	 * @param name What the bytes are, for the log when they cannot be decoded - usually the path they came from
	 * @return std::optional<Image> The decoded image, or nothing when the bytes are not an image the decoder knows
	 * @details For bytes that arrived some other way than a blocking read: the completion of an AsyncFileReader read
	 *			decodes here, on the thread that runs it.
	 */
	[[nodiscard]] static std::optional<Image> Decode(std::span<const std::byte> bytes, Types::ColorSpace colorSpace, std::string_view name);
};

}

#endif // CE_CORE_RENDER_TEXTURE_IMAGE_HPP
