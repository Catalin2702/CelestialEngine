//
// Module: CelestialEngine/Engine/Source/Programs/TextureCompiler
// File: MipChain.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#include "CelestialEngine/TextureCompiler/MipChain.hpp"
// Both implementations live in this one translation unit, static like Core's: the tool is one executable and needs
// no symbol of them anywhere else
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#define STB_IMAGE_RESIZE_STATIC
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include <stb_image_resize2.h>

#include <algorithm>
#include <atomic>
#include <bit>
#include <exception>
#include <format>
#include <memory>
#include <optional>
#include <system_error>
#include <thread>


namespace CE::TextureCompiler {

namespace {

/// Four channels whatever the file holds, as the engine's Image::Decode does: RGBA8 is the one format of the chain
constexpr i32 Channels = 4;

struct StbiDeleter {
	/**
	 * @brief Frees the pixels stb_image allocated
	 * @param data The pixels
	 */
	void operator()(stbi_uc* data) const noexcept { stbi_image_free(data); }
};

/**
 * @brief One side of a level: halved once per level, never below 1 - RHI::GetMipLevelExtent, which the tool cannot link
 */
u32 LevelExtent(const u32 extent, const u32 level) {
	if (extent == 0)
		return 0;

	return level < 32u ? std::max(extent >> level, 1u) : 1u;
}

/**
 * @brief Computes one level of the chain from level 0
 * @details Reads level 0 and writes only the level it returns: stb_image_resize keeps no global state, so any number
 *			of these run at the same time on different levels
 */
std::expected<MipLevel, std::string> ResizeLevel(const MipLevel& level0, const u32 level, const ColorSpace colorSpace) {
	MipLevel mip{
		.width = LevelExtent(level0.width, level),
		.height = LevelExtent(level0.height, level),
	};
	mip.texels.resize(static_cast<std::size_t>(mip.width) * mip.height * Channels);

	// Colour is decoded to linear light, filtered, then encoded back: averaging the sRGB numbers themselves darkens
	// every edge between a bright texel and a dark one. Alpha stays linear in both cases, as the sRGB formats keep it
	const stbir_datatype datatype = colorSpace == ColorSpace::Srgb ? STBIR_TYPE_UINT8_SRGB : STBIR_TYPE_UINT8;

	// STBIR_RGBA: straight alpha, so the colour is weighted by its alpha before averaging. A transparent texel keeps
	// whatever colour the paint program left in it, and unweighted it would bleed into its neighbours as a dark or
	// coloured fringe. Mitchell rather than the GPU's 2x2 box: sharper, with less aliasing. Clamp at the edges, right
	// for an image that does not tile
	const void* const result = stbir_resize(
		level0.texels.data(), static_cast<i32>(level0.width), static_cast<i32>(level0.height), 0,
		mip.texels.data(), static_cast<i32>(mip.width), static_cast<i32>(mip.height), 0,
		STBIR_RGBA, datatype, STBIR_EDGE_CLAMP, STBIR_FILTER_MITCHELL
	);
	if (not result)
		return std::unexpected(std::format("cannot compute level {} ({}x{})", level, mip.width, mip.height));

	return mip;
}

/**
 * @brief How many threads compute the chain, the calling one included
 * @param requested What the caller asked for, 0 for one per core
 * @param levelsToCompute The levels below level 0: a thread with no level left to take would only start and stop
 */
u32 ThreadCount(const u32 requested, const u32 levelsToCompute) {
	// hardware_concurrency answers 0 when it cannot tell: one thread is always a valid answer
	const u32 wanted = requested != 0 ? requested : std::max(std::thread::hardware_concurrency(), 1u);
	return std::clamp(wanted, 1u, std::max(levelsToCompute, 1u));
}

}

std::expected<MipLevel, std::string> LoadSourceImage(const std::filesystem::path& path) {
	i32 width = 0;
	i32 height = 0;
	i32 channelsInFile = 0;

	// No vertical flip: the first row is the top of the image, on disk as in the engine
	const std::unique_ptr<stbi_uc, StbiDeleter> pixels{stbi_load(path.string().c_str(), &width, &height, &channelsInFile, Channels)};
	if (not pixels)
		return std::unexpected(std::format("cannot decode the image ({})", stbi_failure_reason()));

	MipLevel level0{
		.width = static_cast<u32>(width),
		.height = static_cast<u32>(height),
	};

	const auto* const bytes = reinterpret_cast<const std::byte*>(pixels.get());
	level0.texels.assign(bytes, bytes + (static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * Channels));
	return level0;
}

std::expected<std::vector<MipLevel>, std::string> BuildMipChain(const MipLevel& level0, const ColorSpace colorSpace, const u32 threadCount) {
	// The whole chain: the bit width of the longer side, as RHI::GetFullMipLevelCount counts it
	const auto levelCount = static_cast<u32>(std::bit_width(std::max(level0.width, level0.height)));

	// Every slot exists before any thread starts, and each one is written by a single thread: the vectors are never
	// resized while the threads run, so they share nothing but the counter below
	std::vector<MipLevel> chain{levelCount};
	std::vector<std::optional<std::string>> errors{levelCount};
	chain[0] = level0;

	// The next level nobody has taken yet. Every level reads the whole of level 0, so they all cost about the same and
	// "take the next one" spreads them evenly. Relaxed is enough: the counter only has to hand out each level once,
	// and the joins below are what make the slots visible to this thread
	std::atomic<u32> nextLevel{1};

	{
		const auto work = [&] {
			for (u32 level = nextLevel.fetch_add(1, std::memory_order_relaxed); level < levelCount; level = nextLevel.fetch_add(1, std::memory_order_relaxed)) {
				// An exception that leaves a thread ends the process (std::terminate): a failed allocation becomes the
				// error of its level, as a failed resize does
				try {
					if (auto mip = ResizeLevel(level0, level, colorSpace))
						chain[level] = std::move(*mip);
					else
						errors[level] = std::move(mip.error());
				}
				catch (const std::exception& exception) {
					errors[level] = std::format("cannot compute level {} ({})", level, exception.what());
				}
			}
		};
		// The calling thread takes levels too, so threadCount = 1 starts no thread at all
		const u32 threads = ThreadCount(threadCount, levelCount - 1);
		std::vector<std::jthread> helpers;
		helpers.reserve(threads - 1);

		for (u32 i = 1; i < threads; ++i) {
			// A thread the system refuses is not an error: its levels go to the threads already running
			try {
				helpers.emplace_back(work);
			}
			catch (const std::system_error&) {
				break;
			}
		}

		work();
	} // Every jthread joins here: from now on the slots are read by this thread alone

	// The first failure in level order, not the first in time: the same image always reports the same error
	for (auto& error: errors)
		if (error)
			return std::unexpected(std::move(*error));

	return chain;
}

}
