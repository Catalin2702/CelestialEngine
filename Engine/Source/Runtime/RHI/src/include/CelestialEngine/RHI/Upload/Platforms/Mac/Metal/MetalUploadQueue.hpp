//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Upload/Platforms/Mac/Metal
// File: MetalUploadQueue.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

#pragma once

#ifndef CE_RHI_UPLOAD_METALUPLOADQUEUE_HPP
#define CE_RHI_UPLOAD_METALUPLOADQUEUE_HPP

#include "CelestialEngine/RHI/Upload/I_UploadQueue.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <Foundation/Foundation.hpp>


namespace MTL {
class CommandBuffer;
class CommandQueue;
class Device;
class SharedEvent;
}

namespace CE::RHI {

/**
 * @class MetalUploadQueue
 * @brief Uploads through a staging buffer and a blit, on a command queue of its own, and counts batches on a shared event
 * @details Each upload allocates a private texture - the storage only the GPU reaches, laid out the way it samples
 *			fastest - copies the texels into a shared staging buffer, and records a blit from that buffer into the
 *			texture (and the mip chain after it) in the open batch. Submit commits the batch with a signal of the
 *			shared event to the batch's value as its last command: the event's signalled value is how far the GPU
 *			has got, and a ticket is complete once it is reached.
 *
 *			Its own queue, not the frames' one: a queue runs its command buffers one after the other, so a large upload
 *			on the frames' queue would hold the frame behind it. The two queues share nothing but the textures, and a
 *			texture is only handed to a draw once its ticket is complete - after the GPU has finished writing it
 */
class CE_RHI_API MetalUploadQueue final: public I_UploadQueueBase<Types::GraphicsApi::Metal> {
public:
	/**
	 * @brief An empty queue, holding nothing: what the device holds until its constructor builds the real one
	 */
	MetalUploadQueue() = default;

	/**
	 * @brief Creates the queue's command queue and its timeline
	 * @param nativeDevice The device the textures are created on. Borrowed: the device owns this queue and outlives it
	 * @details Throws std::runtime_error when Metal refuses either object
	 */
	explicit MetalUploadQueue(MTL::Device* nativeDevice);

	MetalUploadQueue(const MetalUploadQueue&) = delete;
	MetalUploadQueue(MetalUploadQueue&&) noexcept = default;

	/**
	 * @brief Submits the open batch, if any, and waits for the GPU to finish every batch
	 * @details An open batch holds textures somebody may still be waiting for, so it is sent rather than dropped. The
	 *			wait is on the last batch only: a queue runs its buffers in commit order, so the last one done means
	 *			every one done
	 */
	~MetalUploadQueue() override;

public:
	MetalUploadQueue& operator = (const MetalUploadQueue&) = delete;
	MetalUploadQueue& operator = (MetalUploadQueue&&) noexcept = default;

public:
	/**
	 * @brief Allocates a private texture and records the copy of the descriptor's texels into it, then its mip chain
	 * @param descriptor The texture, initial data included
	 * @return TextureUpload The texture and the ticket of the open batch
	 */
	[[nodiscard]] TextureUpload UploadTexture(const TextureDescriptor& descriptor) override;

	/**
	 * @brief Commits the open batch, ending it with the signal of its value on the timeline
	 */
	void Submit() override;

	/**
	 * @brief Whether the timeline has reached the ticket
	 * @param ticket A ticket from UploadTexture
	 * @return bool True once the GPU has signalled the ticket's value or a later one
	 */
	[[nodiscard]] bool IsComplete(UploadTicket ticket) const override;

private:
	/**
	 * @brief Gets the command buffer of the open batch, opening one when there is none
	 * @return MTL::CommandBuffer* The batch's buffer; throws std::runtime_error when the queue hands back none
	 */
	[[nodiscard]] MTL::CommandBuffer* _GetBatchCommandBuffer();

private:
	MTL::Device* _nativeDevice = nullptr; ///< Borrowed: see the constructor
	NS::SharedPtr<MTL::CommandQueue> _nativeCommandQueue;

	/// How far the GPU has got: signalled to a batch's value by the last command of that batch
	NS::SharedPtr<MTL::SharedEvent> _nativeTimeline;

	/// The batch uploads are recorded into, until Submit commits it. Null when nothing was recorded since
	NS::SharedPtr<MTL::CommandBuffer> _nativeBatchCommandBuffer;
	/// The last batch committed, kept for the destructor to wait on
	NS::SharedPtr<MTL::CommandBuffer> _nativeLastCommandBuffer;

	/// The value the open batch - or the next one, when none is open - signals. Starts at 1: the timeline starts at 0,
	/// and a ticket of 0 is the one that never waits
	u64 _batchValue = 1;
};

}

#endif //CE_RHI_UPLOAD_METALUPLOADQUEUE_HPP
