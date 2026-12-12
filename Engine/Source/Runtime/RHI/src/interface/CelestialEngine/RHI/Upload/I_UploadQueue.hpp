//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Upload
// File: I_UploadQueue.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#pragma once

#ifndef CE_RHI_UPLOAD_I_UPLOADQUEUE_HPP
#define CE_RHI_UPLOAD_I_UPLOADQUEUE_HPP

#include "CelestialEngine/RHI/Texture/I_Texture.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <compare>
#include <memory>
#include <optional>
#include <span>
#include <string_view>


namespace CE::RHI {

struct TextureDescriptor;
class I_Texture;

/**
 * @struct UploadTicket
 * @brief A point on the upload queue's timeline: the upload it was handed out for is done once the queue has reached it
 * @details A number that only grows, the same idea as a D3D12 fence value, a Vulkan timeline semaphore or the value a
 *			Metal shared event is signalled with. Comparing two of them is all there is to know about their order, so
 *			a caller never has to keep a list of what it is waiting for: the latest ticket covers every earlier one.
 *			The default, 0, is a point the queue has always reached - nothing to wait for
 */
struct UploadTicket {
	u64 value = 0;

	/**
	 * @brief Orders two tickets by their place on the timeline
	 * @return std::strong_ordering The order of the two values
	 */
	auto operator <=> (const UploadTicket&) const = default;
};

/**
 * @struct TextureUpload
 * @brief A texture that exists from the moment it is asked for, and the ticket that says when its texels are there
 * @details The texture can be kept, passed around and bound in a descriptor right away; sampling it before the ticket
 *			is complete reads whatever the memory held. That split is the point: the object is cheap and immediate,
 *			the contents are not
 */
struct TextureUpload {
	std::shared_ptr<I_Texture> texture;
	UploadTicket ticket;
};

/**
 * @struct TextureFileLevel
 * @brief Where one mip level of a texture sits in a file: its first byte and its length
 */
struct TextureFileLevel {
	u64 offset = 0;
	u64 size = 0;
};

/**
 * @struct TextureFileSource
 * @brief A file that already holds a texture's levels in the GPU's format, and where each of them is
 * @details What a GPU-ready texture file becomes once its header has been read: the RHI knows no file format, so it is
 *			told where the bytes are rather than how to find them
 */
struct TextureFileSource {
	/// The file, as IO::FileSystem names it. Borrowed for the duration of the call only
	std::string_view virtualPath;
	/// One per mip level, level 0 first. Borrowed for the duration of the call only
	std::span<const TextureFileLevel> levels;

	/**
	 * @brief True when the file's levels are exactly the ones the descriptor asks for, and nothing else is asked
	 * @param descriptor The texture the levels are loaded into
	 * @return bool True for a 2D texture whose every level - mipSource InitialData, no initialData of its own - comes
	 *			from the file at the size GetImageByteSize gives it, and which nothing renders into when it is block
	 *			compressed
	 */
	[[nodiscard]] bool IsValidFor(const TextureDescriptor& descriptor) const {
		if (descriptor.width == 0 or descriptor.height == 0 or not descriptor.initialData.empty() or
				descriptor.mipSource != MipSource::InitialData or descriptor.mipLevelCount < 1 or
				descriptor.mipLevelCount > GetFullMipLevelCount(descriptor.width, descriptor.height) or
				levels.size() != descriptor.mipLevelCount
			)
			return false;

		if (Types::IsBlockCompressed(descriptor.format) and Types::HasAnyFlags(descriptor.usage, Types::TextureUsage::RenderTarget))
			return false;

		for (u32 level = 0; level < descriptor.mipLevelCount; ++level) {
			const u32 levelWidth = GetMipLevelExtent(descriptor.width, level);
			// ReSharper disable once CppTooWideScopeInitStatement
			const u32 levelHeight = GetMipLevelExtent(descriptor.height, level);
			if (levels[level].size != GetImageByteSize(levelWidth, levelHeight, descriptor.format))
				return false;
		}

		return true;
	}
};

/**
 * @class I_UploadQueue
 * @brief Moves texels from the CPU into textures only the GPU can read, without the caller waiting for the copy
 * @details Owned by the device and reached through I_GraphicDevice::GetUploadQueue. An upload is recorded at once and
 *			reaches the GPU at the next Submit, which the renderer calls once per frame: everything asked for in one
 *			frame travels in one batch. Main thread only, like every other device call.
 *
 *			Every backend gives the same answers, whatever it does underneath: Metal copies through a staging buffer on
 *			a queue of its own, and OpenGL - one context, one thread - copies at once and hands out tickets that are
 *			already complete
 */
class I_UploadQueue {
public:
	virtual ~I_UploadQueue() = default;

public:
	/**
	 * @brief Creates a texture and records the copy of the descriptor's initial data into it
	 * @param descriptor What CreateTexture takes, initial data included: an upload with nothing to upload is a
	 *			CreateTexture. A mip chain is built on the GPU after the copy, in the same batch
	 * @return TextureUpload The texture, and the ticket to wait for before sampling it
	 * @details Throws std::runtime_error for a descriptor CreateTexture would refuse, and for one without initial
	 *			data. The initial data is copied before the call returns, so it is borrowed only for the call
	 */
	[[nodiscard]] virtual TextureUpload UploadTexture(const TextureDescriptor& descriptor) = 0;

	/**
	 * @brief Whether this queue can load a texture straight from a file, with UploadTextureFromFile
	 * @return bool True when the GPU reads the file itself; false when the texels have to go through the CPU
	 * @details Asked before choosing the file to read: a GPU-ready file is worth opening only when nothing has to be
	 *			done to its texels, and only this queue knows whether the backend has a way to do that
	 */
	[[nodiscard]] virtual bool SupportsFileUploads() const = 0;

	/**
	 * @brief Creates a texture and records the load of its levels from a file into it, without the CPU touching them
	 * @param descriptor The texture, without initial data: mipSource InitialData, every level from the file
	 * @param source The file and where each level sits in it, as TextureFileSource::IsValidFor accepts them
	 * @return std::optional<TextureUpload> The texture, and the ticket to wait for before sampling it - the same timeline
	 *			as UploadTexture; nothing - logged - when the file cannot be opened or ends before its last level
	 * @details A missing or damaged file is the disk's doing, so it is an answer and not an exception: the caller falls
	 *			back to another file or goes without. Throws std::runtime_error only for a caller's mistake: a queue with
	 *			no file uploads (SupportsFileUploads), or a source that does not match the descriptor. The file is read by
	 *			the GPU after the call returns, so it must stay where it is until the ticket completes
	 */
	[[nodiscard]] virtual std::optional<TextureUpload> UploadTextureFromFile(const TextureDescriptor& descriptor, const TextureFileSource& source) = 0;

public:
	/**
	 * @brief Sends every upload recorded since the last Submit to the GPU, as one batch
	 * @details Cheap when nothing was recorded: there is no empty batch to send
	 */
	virtual void Submit() = 0;

public:
	/**
	 * @brief Whether the GPU has finished the upload a ticket was handed out for, and every one before it
	 * @param ticket A ticket from UploadTexture
	 * @return bool True once the texture can be sampled
	 * @details Never blocks: a caller that needs the texture asks again next frame. A ticket whose batch was never
	 *			submitted is never complete
	 */
	[[nodiscard]] virtual bool IsComplete(UploadTicket ticket) const = 0;

	/**
	 * @brief Which graphics API this queue belongs to
	 * @return Types::GraphicsApi Its backend
	 */
	[[nodiscard]] virtual Types::GraphicsApi GetGraphicApi() const = 0;
};

template <Types::GraphicsApi Api>
class I_UploadQueueBase: public I_UploadQueue {
public:
	/**
	 * @brief Which graphics API this queue belongs to: the one the class was instantiated for
	 * @return Types::GraphicsApi Api
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return Api; }
};

}

#endif //CE_RHI_UPLOAD_I_UPLOADQUEUE_HPP
