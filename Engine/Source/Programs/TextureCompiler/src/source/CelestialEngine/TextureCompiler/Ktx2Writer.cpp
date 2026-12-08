//
// Module: CelestialEngine/Engine/Source/Programs/TextureCompiler
// File: Ktx2Writer.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#include "CelestialEngine/TextureCompiler/Ktx2Writer.hpp"

#include <ktx.h>

#include <cstring>
#include <format>
#include <memory>
#include <system_error>


namespace CE::TextureCompiler {

namespace {

// The VkFormat values KTX 2.0 names its formats with (vulkan_core.h), written as numbers: the tool includes no Vulkan
// header, and Core::BakedTexture reads the same two back
constexpr u32 VkFormatR8G8B8A8Unorm = 37;
constexpr u32 VkFormatR8G8B8A8Srgb = 43;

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


}

std::expected<void, std::string> WriteKtx2(const std::filesystem::path& path, std::span<const MipLevel> levels, ColorSpace colorSpace) {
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
