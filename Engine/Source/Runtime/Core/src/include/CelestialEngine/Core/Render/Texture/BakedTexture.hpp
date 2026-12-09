//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Texture
// File: BakedTexture.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-09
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


namespace CE::RHI {
class I_GraphicDevice;
}

namespace CE::Core {

/**
 * @struct BakedTexture
 * @brief A texture CE_TextureCompiler baked at build time: every mip level, in a format the GPU samples as it is
 * @details Image's counterpart for files that need no image decoding. A UASTC file is transcoded once, when it is
 *			parsed, into the format the device was asked for; a raw one is copied as it is. Either way the texture is
 *			uploaded with MipSource::InitialData and the GPU computes nothing. Knows no backend, like Image: the device
 *			copies the levels once and the struct can be dropped right after
 */
struct CE_CORE_API BakedTexture {
	u32 width = 0;
	u32 height = 0;
	u32 mipLevelCount = 0;
	Types::PixelFormat format = Types::PixelFormat::None;

	/// Every level, level 0 first, each tightly packed right after the one above it: TextureDescriptor::initialData
	/// with MipSource::InitialData. Rows of blocks for a block-compressed format
	std::vector<std::byte> levels{};

	/**
	 * @brief The best format a device samples that a UASTC file can be transcoded to: BC7, else BC3, else RGBA8
	 * @param device The device the texture will be uploaded to
	 * @return Types::PixelFormat BC7RGBAUnorm, BC3RGBAUnorm or RGBA8Unorm - without sRGB: whether the texels are
	 *			colour is the file's to say, and Parse adds it
	 * @details Asked on the thread that owns the device, before the work goes to a worker: Parse only receives the
	 *			answer, so it never touches the device. RGBA8 is the fallback every device samples, at four times the memory
	 */
	[[nodiscard]] static Types::PixelFormat ChooseTranscodeFormat(const RHI::I_GraphicDevice& device);

	/**
	 * @brief Reads a KTX 2.0 file already in memory, transcoding it when it is UASTC
	 * @param bytes The whole file, as FileSystem::ReadBytes or an asynchronous read hands it over
	 * @param name What the bytes are, for the log when they cannot be read - usually the path they came from
	 * @param transcodeFormat What a UASTC file becomes: BC7RGBAUnorm, BC3RGBAUnorm or RGBA8Unorm, as
	 *			ChooseTranscodeFormat answers (an sRGB variant is taken as its plain twin). A raw file ignores it
	 * @return std::optional<BakedTexture> The texture, or nothing when the bytes are not a texture the engine can use
	 * @details Only what CE_TextureCompiler writes is accepted: one 2D image (no array, no cube, no depth), every level
	 *			present, UASTC (zstd or not) or RGBA8 / RGBA8 sRGB. Anything else is a file from another tool or a
	 *			damaged one, and is refused - logged here, with the reason - rather than guessed at. Safe on any thread,
	 *			several at once: it is meant for a worker, as transcoding a large texture takes milliseconds
	 */
	[[nodiscard]] static std::optional<BakedTexture> Parse(std::span<const std::byte> bytes, std::string_view name, Types::PixelFormat transcodeFormat);
};

}

#endif //CE_CORE_RENDER_TEXTURE_BAKEDTEXTURE_HPP
