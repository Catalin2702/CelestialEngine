//
// Module: CelestialEngine/Engine/Source/Programs/TextureCompiler
// File: Ktx2Writer.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-11
//

#include "CelestialEngine/TextureCompiler/Ktx2Writer.hpp"

#include <ktx.h>

#include <algorithm>
#include <format>
#include <memory>
#include <system_error>
#include <thread>


namespace CE::TextureCompiler {

namespace {

// The VkFormat values KTX 2.0 names its formats with (vulkan_core.h), written as numbers: the tool includes no Vulkan
// header, and Core::BakedTexture reads the same two back
constexpr u32 VkFormatR8G8B8A8Unorm = 37;
constexpr u32 VkFormatR8G8B8A8Srgb = 43;

/// zstd's level for the UASTC blocks: 1 is fastest, 22 smallest. 18 is close to the smallest at a fraction of its time,
/// and the file is written once, at build time, while inflating costs the same whatever the level
constexpr ktx_uint32_t ZstdLevel = 18;

struct KtxTextureDeleter {
	/**
	 * @brief Frees the texture libktx allocated, its levels with it
	 * @param texture The texture
	 */
	void operator()(ktxTexture2* texture) const noexcept { ktxTexture2_Destroy(texture); }
};

/**
 * @brief Adds a key/value pair to the file's metadata, the value with its NUL as KTX 2.0 asks
 */
KTX_error_code AddMetadata(ktxTexture2* texture, const char* key, const char* value) {
	return ktxHashList_AddKVPair(&texture->kvDataHead, key, static_cast<u32>(std::strlen(value) + 1), value);
}

/**
 * @brief Encodes every level of an RGBA8 texture to UASTC
 * @param texture The texture, its levels filled; replaced in place by the encoded ones
 * @return The reason, when the encoder fails
 * @details The default UASTC level (2 of 0-4) is the usual trade between the encoder's time and the blocks' quality.
 *			No RDO: it makes the blocks compress better under zstd by allowing them more error, a choice per texture
 *			that a texture.json key could offer later
 */
std::expected<void, std::string> EncodeUastc(ktxTexture2* texture) {
	ktxBasisParams params{};
	params.structSize = sizeof(params);
	params.uastc = KTX_TRUE;
	params.uastcFlags = KTX_PACK_UASTC_LEVEL_DEFAULT;
	params.threadCount = std::max(1u, std::thread::hardware_concurrency());

	if (const auto result = ktxTexture2_CompressBasisEx(texture, &params); result != KTX_SUCCESS)
		return std::unexpected(std::format("cannot encode the levels to UASTC ({})", ktxErrorString(result)));

	if (const auto result = ktxTexture2_DeflateZstd(texture, ZstdLevel); result != KTX_SUCCESS)
		return std::unexpected(std::format("cannot compress the levels with zstd ({})", ktxErrorString(result)));

	return {};
}

/**
 * @brief Finishes a UASTC texture the way the encoding asks: zstd for Uastc, a transcode for Astc and Bc7
 * @param texture The texture, its levels UASTC; replaced in place
 * @param encoding Uastc, Astc or Bc7
 * @return The reason, when the step fails
 * @details The transcode is libktx's, the one Core::BakedTexture runs at load time: a GPU-ready file holds exactly
 *			the texels the UASTC one becomes on that GPU. The format and the data format descriptor follow, sRGB kept
 */
std::expected<void, std::string> FinishUastc(ktxTexture2* texture, const Encoding encoding) {
	if (encoding == Encoding::Uastc) {
		if (const auto result = ktxTexture2_DeflateZstd(texture, ZstdLevel); result != KTX_SUCCESS)
			return std::unexpected(std::format("cannot compress the levels with zstd ({})", ktxErrorString(result)));

		return {};
	}

	const auto target = encoding == Encoding::Astc ? KTX_TTF_ASTC_4x4_RGBA : KTX_TTF_BC7_RGBA;
	if (const auto result = ktxTexture2_TranscodeBasis(texture, target, 0); result != KTX_SUCCESS)
		return std::unexpected(std::format("cannot transcode the levels ({})", ktxErrorString(result)));

	return {};
}

}

std::expected<void, std::string> WriteKtx2(const std::filesystem::path& path, const std::span<const MipLevel> levels, const ColorSpace colorSpace, const Encoding encoding) {
	if (levels.empty())
		return std::unexpected("there is no level to write");

	ktxTextureCreateInfo createInfo{};
	createInfo.vkFormat = colorSpace == ColorSpace::Srgb ? VkFormatR8G8B8A8Srgb : VkFormatR8G8B8A8Unorm;
	createInfo.baseWidth = levels.front().width;
	createInfo.baseHeight = levels.front().height;
	createInfo.baseDepth = 1;
	createInfo.numDimensions = 2;
	createInfo.numLevels = static_cast<ktx_uint32_t>(levels.size());
	createInfo.numLayers = 1;
	createInfo.numFaces = 1;
	createInfo.isArray = KTX_FALSE;
	// The levels are in the file: a loader must not compute them again
	createInfo.generateMipmaps = KTX_FALSE;

	ktxTexture2* rawTexture = nullptr;
	if (const auto result = ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &rawTexture); result != KTX_SUCCESS)
		return std::unexpected(std::format("cannot create the texture ({})", ktxErrorString(result)));

	const std::unique_ptr<ktxTexture2, KtxTextureDeleter> texture{rawTexture};

	for (ktx_uint32_t level = 0; level < createInfo.numLevels; ++level) {
		const auto& texels = levels[level].texels;
		const auto result = ktxTexture_SetImageFromMemory(ktxTexture(texture.get()), level, 0, 0,
			reinterpret_cast<const ktx_uint8_t*>(texels.data()), texels.size());
		if (result != KTX_SUCCESS)
			return std::unexpected(std::format("cannot create level {} ({})", level, ktxErrorString(result)));
	}

	// After the levels and before the metadata: the encoder replaces the levels and the data format descriptor, and
	// reads and removes keys of its own (KTXswizzle); ours are added to the texture as it will be written
	if (encoding == Encoding::Raw) {
		if (const auto encoded = EncodeUastc(texture.get()); not encoded)
			return encoded;
		if (const auto finished = FinishUastc(texture.get(), encoding); not finished)
			return finished;
	}

	// "rd": x grows to the right, y downwards - the first row is the top, as in the engine. Viewers read it to show the
	// image the right way up; the writer key says which tool made the file
	if (AddMetadata(texture.get(), KTX_ORIENTATION_KEY, "rd") != KTX_SUCCESS or AddMetadata(texture.get(), KTX_WRITER_KEY, "CE_TextureCompiler") != KTX_SUCCESS)
		return std::unexpected("cannot add the metadata");

	std::error_code errorCode;
	std::filesystem::create_directories(path.parent_path(), errorCode);

	if (const auto result = ktxTexture2_WriteToNamedFile(texture.get(), path.string().c_str()); result != KTX_SUCCESS)
		return std::unexpected(std::format("cannot write the file ({})", ktxErrorString(result)));

	return {};
}

}
