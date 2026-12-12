//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Texture
// File: BakedTexture.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#pragma once

#ifndef CE_CORE_RENDER_TEXTURE_BAKEDTEXTURE_HPP
#define CE_CORE_RENDER_TEXTURE_BAKEDTEXTURE_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/RHI/Upload/I_UploadQueue.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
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
	 * @brief The best format a device samples that a UASTC file can be transcoded to: ASTC, else BC7, else BC3, else RGBA8
	 * @param device The device the texture will be uploaded to
	 * @return Types::PixelFormat ASTC4x4RGBAUnorm, BC7RGBAUnorm, BC3RGBAUnorm or RGBA8Unorm - without sRGB: whether the
	 *			texels are color is the file's to say, and Parse adds it. ASTC first: UASTC is a subset of ASTC 4x4,
	 *			so that transcode only rewrites each block's header, while BC7 has to re-fit every block
	 * @details Asked on the thread that owns the device, before the work goes to a worker: Parse only receives the
	 *			answer, so it never touches the device. RGBA8 is the fallback every device samples, at four times the memory
	 */
	[[nodiscard]] static Types::PixelFormat ChooseTranscodeFormat(const RHI::I_GraphicDevice& device);

	/**
	 * @brief The format of the GPU-ready copy worth looking for on a device: ASTC, else BC7, when its queue loads files
	 * @param device The device the texture will be uploaded to; its upload queue is asked too
	 * @return std::optional<Types::PixelFormat> ASTC4x4RGBAUnorm or BC7RGBAUnorm, without sRGB; nothing when the queue
	 *			cannot load from a file or the device samples neither - the UASTC file is the one to read then
	 * @details A GPU-ready copy (ce_configure_application's TEXTURE_FORMATS) only pays off when it goes from the disk to
	 *			the texture untouched; read through the CPU it is twice the bytes of the UASTC file for a transcode saved
	 */
	[[nodiscard]] static std::optional<Types::PixelFormat> ChooseGpuReadyFormat(RHI::I_GraphicDevice& device);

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

	/**
	 * @brief The path of a texture's GPU-ready copy: "Textures/Logo.ktx2" in ASTC is "Textures/Logo.astc.ktx2"
	 * @param path The texture's own path, ending in .ktx2
	 * @param format ASTC4x4RGBAUnorm or BC7RGBAUnorm, sRGB or not
	 * @return std::string The copy's path; empty for a format no copy is baked in, or a path that is not a .ktx2
	 * @details The rule ce_get_baked_texture_name (Engine/CMake/CEApplication.cmake) writes the files by: the two
	 *			must agree, and the tests hold them to it
	 */
	[[nodiscard]] static std::string GetGpuReadyPath(std::string_view path, Types::PixelFormat format);
};

/**
 * @struct BakedTextureLayout
 * @brief Where the levels of a GPU-ready KTX 2.0 file are, read from its head alone: what a file upload needs
 * @details The texels themselves are never read by the CPU: the header says what the texture is, the level index where
 *			each level starts, and the GPU loads them from there (RHI::I_UploadQueue::UploadTextureFromFile)
 */
struct CE_CORE_API BakedTextureLayout {
	u32 width = 0;
	u32 height = 0;
	u32 mipLevelCount = 0;
	Types::PixelFormat format = Types::PixelFormat::None;

	/// Every level, level 0 first: its offset in the file and its length
	std::vector<RHI::TextureFileLevel> levels{};

	/// How much of a file Read needs: the 80-byte header and the level index of a full chain of 16 levels, the most a
	/// texture of up to 32768x32768 has. Reading this much from any file is enough, whatever its level count
	static constexpr u64 HeadSize = 80 + 16 * 24;

	/**
	 * @brief Reads the header and the level index of a KTX 2.0 file that needs no transcoding
	 * @param head The file's first bytes: HeadSize of them, or the whole file when it is shorter
	 * @param name What the bytes are, for the log when they cannot be used
	 * @return std::optional<BakedTextureLayout> The layout, or nothing - logged - for a file that is not one 2D texture
	 *			in a format the engine names, without supercompression, every level of the size its format gives it
	 * @details Only the head: whether the file really is as long as its index says is found by the load itself. KTX 2.0
	 *			is little-endian, as every CPU the engine runs on
	 */
	[[nodiscard]] static std::optional<BakedTextureLayout> Read(std::span<const std::byte> head, std::string_view name);
};

}

#endif //CE_CORE_RENDER_TEXTURE_BAKEDTEXTURE_HPP
