//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Texture
// File: Image.cpp
// Created by: Catalin Chirosca
// Created: 2026-11-23
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#include "CelestialEngine/Core/Render/Texture/Image.hpp"
#include "CelestialEngine/IO/FileSystem/FileSystem.hpp"
#include "CelestialEngine/Tools/Log/Log.hpp"

// The decoder is compiled here and nowhere else: the implementation macro may appear in exactly one translation unit,
// and STB_IMAGE_STATIC gives every stbi_* function internal linkage, so a game that links its own copy of stb_image
// cannot collide with the engine's
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <limits>
#include <memory>


namespace CE::Core {

namespace {

struct StbiDeleter {
	/**
	 * @brief Frees the pixels stb_image allocated
	 * @param data The pixels
	 */
	void operator()(stbi_uc* data) const noexcept { stbi_image_free(data); }
};
using StbiPixels = std::unique_ptr<stbi_uc, StbiDeleter>;

}

std::optional<Image> Image::Load(const std::string_view path, const Types::ColorSpace colorSpace) {
	// The bytes come through the file system, never through stbi_load(path): a virtual path is not an OS path, and a
	// mount may one day be an archive with no file on disk at all. The decoder only ever sees memory
	const auto ioImageBytes = IO::FileSystem::ReadBytes(path);
	if (not ioImageBytes) [[unlikely]] {
		CE_CORE_ERROR("Image::Load: Cannot read '{}' ({})", path, ioImageBytes.error());
		return std::nullopt;
	}

	return Decode(*ioImageBytes, colorSpace, path);
}

std::optional<Image> Image::Decode(const std::span<const std::byte> bytes, const Types::ColorSpace colorSpace, const std::string_view name) {
	// stb measures its input with an int
	if (bytes.size() > static_cast<std::size_t>(std::numeric_limits<i32>::max())) [[unlikely]] {
		CE_CORE_ERROR("Image::Decode: '{}' is {} bytes, more than the decoder can read!", name, bytes.size());
		return std::nullopt;
	}

	// Four, whatever the file holds: stb expands grey, grey+alpha and RGB to RGBA, and alpha defaults to opaque
	constexpr int RequestedChannels = 4;

	i32 width = 0;
	i32 height = 0;
	i32 channelsInFile = 0;

	// No vertical flip. stb hands back the top row first, and on every backend v = 0 reads the first row uploaded -
	// so v = 0 is the top of the image everywhere, and the quad's UVs say so instead of the loader turning it round
	const StbiPixels pixels{stbi_load_from_memory(
		reinterpret_cast<const stbi_uc*>(bytes.data()), static_cast<i32>(bytes.size()),
		&width, &height, &channelsInFile, RequestedChannels
	)};
	if (not pixels) [[unlikely]] {
		CE_CORE_ERROR("Image::Decode: Cannot decode '{}' ({})", name, stbi_failure_reason());
		return std::nullopt;
	}

	Image image{
		.width = static_cast<u32>(width),
		.height = static_cast<u32>(height),
		// The same bytes either way: the format only tells the GPU whether to decode them when a shader reads them
		.format = colorSpace == Types::ColorSpace::Srgb ? Types::PixelFormat::RGBA8UnormSrgb : Types::PixelFormat::RGBA8Unorm,
	};

	const auto* imageBytes = reinterpret_cast<const std::byte*>(pixels.get());
	const auto size = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * RequestedChannels;
	image.pixels.assign(imageBytes, imageBytes + size);

	return image;
}

}
