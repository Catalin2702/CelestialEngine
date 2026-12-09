//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Texture
// File: BakedTexture.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-09
//

#include "CelestialEngine/Core/Render/Texture/BakedTexture.hpp"
#include "CelestialEngine/RHI/Device/I_GraphicDevice.hpp"
#include "CelestialEngine/RHI/Texture/I_Texture.hpp"
#include "CelestialEngine/Tools/Log/Log.hpp"

#include <ktx.h>

#include <atomic>
#include <memory>
#include <mutex>


namespace CE::Core {

namespace {

// The VkFormat values (vulkan_core.h) a texture can have once libktx is done with it: the two CE_TextureCompiler
// writes raw, and the four a UASTC file transcodes to
constexpr u32 VkFormatR8G8B8A8Unorm = 37;
constexpr u32 VkFormatR8G8B8A8Srgb = 43;
constexpr u32 VkFormatBc3UnormBlock = 137;
constexpr u32 VkFormatBc3SrgbBlock = 138;
constexpr u32 VkFormatBc7UnormBlock = 145;
constexpr u32 VkFormatBc7SrgbBlock = 146;

struct KtxTextureDeleter {
	/**
	 * @brief Frees the texture libktx allocated, its levels with it
	 * @param texture The texture
	 */
	void operator()(ktxTexture2* texture) const noexcept { ktxTexture2_Destroy(texture); }
};

/**
 * @brief The engine's format for a VkFormat libktx leaves a texture in
 */
std::optional<Types::PixelFormat> FromVkFormat(const u32 vkFormat) {
	switch (vkFormat) {
		case VkFormatR8G8B8A8Unorm: return Types::PixelFormat::RGBA8Unorm;
		case VkFormatR8G8B8A8Srgb: return Types::PixelFormat::RGBA8UnormSrgb;
		case VkFormatBc3UnormBlock: return Types::PixelFormat::BC3RGBAUnorm;
		case VkFormatBc3SrgbBlock: return Types::PixelFormat::BC3RGBAUnormSrgb;
		case VkFormatBc7UnormBlock: return Types::PixelFormat::BC7RGBAUnorm;
		case VkFormatBc7SrgbBlock: return Types::PixelFormat::BC7RGBAUnormSrgb;
		default:
			return std::nullopt;
	}
}

/**
 * @brief libktx's name for what a UASTC file becomes, for a format ChooseTranscodeFormat can answer
 */
std::optional<ktx_transcode_fmt_e> ToTranscodeFormat(const Types::PixelFormat format) {
	switch (Types::WithoutSrgb(format)) {
		case Types::PixelFormat::BC7RGBAUnorm: return KTX_TTF_BC7_RGBA;
		case Types::PixelFormat::BC3RGBAUnorm: return KTX_TTF_BC3_RGBA;
		case Types::PixelFormat::RGBA8Unorm: return KTX_TTF_RGBA32;
		default:
			return std::nullopt;
	}
}

/**
 * @brief Transcodes a UASTC texture in place, safe to call from several workers at once
 * @details libktx fills the transcoder's tables on its first transcode, behind a plain static bool: two threads arriving
 *			together would both fill them, a data race. So the first transcodes run one at a time, under a mutex, until
 *			one has finished; from then on the tables are read only and transcodes run side by side. The flag is
 *			stored with release and read with acquire, so a thread that sees it set also sees the filled tables
 */
KTX_error_code TranscodeUastc(ktxTexture2* texture, const ktx_transcode_fmt_e format) {
	static std::mutex firstTranscodeMutex;
	static std::atomic tablesReady{false};

	if (tablesReady.load(std::memory_order_acquire))
		return ktxTexture2_TranscodeBasis(texture, format, 0);

	const std::scoped_lock lock{firstTranscodeMutex};
	const auto result = ktxTexture2_TranscodeBasis(texture, format, 0);
	if (result == KTX_SUCCESS)
		tablesReady.store(true, std::memory_order_release);

	return result;
}

}

Types::PixelFormat BakedTexture::ChooseTranscodeFormat(const RHI::I_GraphicDevice& device) {
	using namespace Types;
	for (const auto format: {PixelFormat::BC7RGBAUnorm, PixelFormat::BC3RGBAUnorm})
		if (device.SupportsTextureFormat(format))
			return format;

	return PixelFormat::RGBA8Unorm;
}

std::optional<BakedTexture> BakedTexture::Parse(const std::span<const std::byte> bytes, const std::string_view name, const Types::PixelFormat transcodeFormat) {
	const auto refuse = [name](const std::string_view reason) -> std::optional<BakedTexture> {
		CE_CORE_ERROR("BakedTexture::Parse: Cannot read '{}' ({})", name, reason);
		return std::nullopt;
	};

	// libktx checks the identifier, the header, the level index against the file's size and the data format
	// descriptor, and inflates zstd levels as it loads them: everything the engine's own reader used to check by hand
	ktxTexture2* rawTexture = nullptr;
	const auto created = ktxTexture2_CreateFromMemory(reinterpret_cast<const ktx_uint8_t*>(bytes.data()), bytes.size(),
		KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &rawTexture);
	if (created != KTX_SUCCESS) [[unlikely]]
		return refuse(ktxErrorString(created));

	const std::unique_ptr<ktxTexture2, KtxTextureDeleter> texture{rawTexture};

	if (texture->numDimensions != 2 or texture->isArray or texture->isCubemap or texture->numFaces != 1) [[unlikely]]
		return refuse("not a single 2D texture");

	// 0 levels would mean "generate the chain when loading", which libktx turns into 1 and generateMipmaps: the engine
	// bakes the chain so that nothing is generated
	if (texture->generateMipmaps or texture->numLevels > RHI::GetFullMipLevelCount(texture->baseWidth, texture->baseHeight)) [[unlikely]]
		return refuse("a level count no baked texture has");

	if (ktxTexture2_NeedsTranscoding(texture.get())) {
		const auto target = ToTranscodeFormat(transcodeFormat);
		if (not target) [[unlikely]]
			return refuse("asked to transcode to a format UASTC is not turned into");

		if (const auto result = TranscodeUastc(texture.get(), *target); result != KTX_SUCCESS) [[unlikely]]
			return refuse(ktxErrorString(result));
	}

	// After transcoding the format is the target's, sRGB when the file's descriptor says colour
	const auto format = FromVkFormat(texture->vkFormat);
	if (not format) [[unlikely]]
		return refuse("a format the engine does not load");

	BakedTexture result{
		.width = texture->baseWidth,
		.height = texture->baseHeight,
		.mipLevelCount = texture->numLevels,
		.format = *format,
	};
	result.levels.resize(RHI::GetMipChainByteSize(result.width, result.height, *format, texture->numLevels));

	// The file keeps the smallest level first, so a viewer can show something before the rest has arrived; the index
	// says where each one is. They are copied out in the order the engine wants, level 0 first
	for (u32 level = 0; level < result.mipLevelCount; ++level) {
		const auto destination = RHI::GetMipChainByteSize(result.width, result.height, result.format, level);
		const auto expectedLength = RHI::GetMipChainByteSize(result.width, result.height, result.format, level + 1) - destination;

		ktx_size_t offset = 0;
		if (ktxTexture_GetImageOffset(ktxTexture(texture.get()), level, 0, 0, &offset) != KTX_SUCCESS or
			ktxTexture_GetImageSize(ktxTexture(texture.get()), level) != expectedLength) [[unlikely]]
			return refuse("a level does not match the texture's size");

		std::memcpy(result.levels.data() + destination, ktxTexture_GetData(ktxTexture(texture.get())) + offset, expectedLength);
	}

	return result;
}

}
