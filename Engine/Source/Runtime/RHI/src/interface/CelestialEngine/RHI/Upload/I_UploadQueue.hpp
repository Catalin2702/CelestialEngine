//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Upload
// File: I_UploadQueue.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

#pragma once

#ifndef CE_RHI_UPLOAD_I_UPLOADQUEUE_HPP
#define CE_RHI_UPLOAD_I_UPLOADQUEUE_HPP

#include "CelestialEngine/Types/Types.hpp"

#include <compare>
#include <memory>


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
	 * @brief Sends every upload recorded since the last Submit to the GPU, as one batch
	 * @details Cheap when nothing was recorded: there is no empty batch to send
	 */
	virtual void Submit() = 0;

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
