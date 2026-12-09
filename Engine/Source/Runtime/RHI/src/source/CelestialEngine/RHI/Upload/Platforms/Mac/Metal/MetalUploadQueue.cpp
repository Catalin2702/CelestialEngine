//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Upload/Platforms/Mac/Metal
// File: MetalUploadQueue.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-09
//

#include "CelestialEngine/RHI/Upload/Platforms/Mac/Metal/MetalUploadQueue.hpp"
#include "CelestialEngine/RHI/Conversion/Platforms/Mac/Metal/MetalConversion.hpp"
#include "CelestialEngine/RHI/Texture/Platforms/Mac/Metal/MetalTexture.hpp"
#include "CelestialEngine/Tools/Log/Log.hpp"

#include <Metal/Metal.hpp>

#include <cassert>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>


namespace CE::RHI {

MetalUploadQueue::MetalUploadQueue(MTL::Device* nativeDevice): _nativeDevice(nativeDevice) {
	if (not _nativeDevice) [[unlikely]] {
		constexpr auto error = "MetalUploadQueue::MetalUploadQueue: An upload queue needs a device!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	_nativeCommandQueue = NS::TransferPtr(_nativeDevice->newCommandQueue());
	if (not _nativeCommandQueue) [[unlikely]] {
		constexpr auto error = "MetalUploadQueue::MetalUploadQueue: Could not create the MTL::CommandQueue!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	// Shared rather than plain MTL::Event: only a shared event lets the CPU read how far the GPU has got
	_nativeTimeline = NS::TransferPtr(_nativeDevice->newSharedEvent());
	if (not _nativeTimeline) [[unlikely]] {
		constexpr auto error = "MetalUploadQueue::MetalUploadQueue: Could not create the MTL::SharedEvent!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	// What a GPU capture shows, which is how the uploads are told apart from the frames there
	_nativeCommandQueue->setLabel(NS::String::string("UploadQueue", NS::UTF8StringEncoding));
	_nativeTimeline->setLabel(NS::String::string("UploadTimeline", NS::UTF8StringEncoding));
}

MetalUploadQueue::~MetalUploadQueue() {
	Submit();

	if (_nativeLastCommandBuffer)
		_nativeLastCommandBuffer->waitUntilCompleted();
}

TextureUpload MetalUploadQueue::UploadTexture(const TextureDescriptor& descriptor) {
	assert(_nativeCommandQueue and "MetalUploadQueue: The queue was moved from, or never built!");

	if (descriptor.initialData.empty()) [[unlikely]] {
		constexpr auto error = "MetalUploadQueue::UploadTexture: An upload needs initial data!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	// The same checks MetalTexture makes, made here because this texture never goes through that constructor
	if (descriptor.width == 0 or descriptor.height == 0 or not descriptor.IsEmptyOrValidInitialData() or
		not descriptor.IsValidMipLevelCount() or not descriptor.IsValidBlockCompressedUse()) [[unlikely]]
	{
		const auto error = std::format("MetalUploadQueue::UploadTexture: {} bytes and {} mip levels cannot make a {}x{} {} texture!",
			descriptor.initialData.size(), descriptor.mipLevelCount, descriptor.width, descriptor.height, descriptor.format);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	// The command buffer, the encoders and the descriptor's strings come back autoreleased, and an upload is usually
	// made from a coroutine resumed outside any frame's pool: this one releases them when the function returns
	const auto autoreleasePool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());

	// Private: the GPU's own memory, which the CPU cannot map. It is what lets the driver lay the texels out - and
	// compress them - the way the GPU samples fastest, which a shared texture the CPU writes row by row never gets
	const auto textureDescriptor = NS::TransferPtr(MTL::TextureDescriptor::alloc()->init());
	textureDescriptor->setWidth(descriptor.width);
	textureDescriptor->setHeight(descriptor.height);
	textureDescriptor->setPixelFormat(ToMetal(descriptor.format));
	textureDescriptor->setUsage(ToMetal(descriptor.usage));
	textureDescriptor->setTextureType(MTL::TextureType2D);
	textureDescriptor->setMipmapLevelCount(descriptor.mipLevelCount);
	textureDescriptor->setStorageMode(MTL::StorageModePrivate);

	auto nativeTexture = NS::TransferPtr(_nativeDevice->newTexture(textureDescriptor.get()));
	if (not nativeTexture) [[unlikely]] {
		const auto error = std::format("MetalUploadQueue::UploadTexture: Could not allocate a {}x{} texture!", descriptor.width, descriptor.height);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	if (not descriptor.debugName.empty()) {
		// NS::String::string reads up to a NUL, which a string_view does not promise: copy it into one that does
		const std::string label{descriptor.debugName};
		nativeTexture->setLabel(NS::String::string(label.c_str(), NS::UTF8StringEncoding));
	}

	// The staging buffer: memory both sides reach, which the blit reads from - every level the descriptor brings, in
	// one buffer. newBuffer copies the texels before it returns, so the caller's span is free again from here on.
	// Released at the end of this function by us, but not destroyed: the command buffer keeps every resource it
	// references alive until it completes
	const auto stagingBuffer = NS::TransferPtr(_nativeDevice->newBuffer(descriptor.initialData.data(), descriptor.initialData.size(), MTL::ResourceStorageModeShared));
	if (not stagingBuffer) [[unlikely]] {
		const auto error = std::format("MetalUploadQueue::UploadTexture: Could not allocate {} bytes of staging!", descriptor.initialData.size());
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	MTL::CommandBuffer* const commandBuffer = _GetBatchCommandBuffer();

	// One copy per level, all in one pass: each reads the buffer from where the levels above it end, and writes its own
	// level, so none of them waits for another
	MTL::BlitCommandEncoder* const copyEncoder = commandBuffer->blitCommandEncoder();
	for (u32 level = 0; level < descriptor.GetInitialDataLevelCount(); ++level) {
		const u32 levelWidth = GetMipLevelExtent(descriptor.width, level);
		const u32 levelHeight = GetMipLevelExtent(descriptor.height, level);
		// Counted in blocks, the size in texels: Metal reads the source as rows of blocks, and takes the level's real
		// size even when it does not fill its last block - a 2x2 level of BC7 is one block, its size still 2x2
		const auto bytesPerRow = GetRowByteSize(levelWidth, descriptor.format);
		const auto bytesPerImage = GetImageByteSize(levelWidth, levelHeight, descriptor.format);
		const auto sourceOffset = GetMipChainByteSize(descriptor.width, descriptor.height, descriptor.format, level);

		copyEncoder->copyFromBuffer(stagingBuffer.get(), sourceOffset, bytesPerRow, bytesPerImage,
			MTL::Size::Make(levelWidth, levelHeight, 1), nativeTexture.get(), 0, level, MTL::Origin::Make(0, 0, 0));
	}
	copyEncoder->endEncoding();

	// A pass of its own: Metal orders two passes that touch the same texture, so the mips are computed from the level
	// the copy has finished writing, not from the one it is still writing. A baked chain has nothing left to compute
	if (descriptor.NeedsMipGeneration()) {
		MTL::BlitCommandEncoder* const mipEncoder = commandBuffer->blitCommandEncoder();
		mipEncoder->generateMipmaps(nativeTexture.get());
		mipEncoder->endEncoding();
	}

	return {
		.texture = std::make_shared<MetalTexture>(std::move(nativeTexture), descriptor),
		.ticket = {
			.value = _batchValue
		},
	};
}

void MetalUploadQueue::Submit() {
	if (not _nativeBatchCommandBuffer)
		return;

	// The batch's last command: the GPU signals it once everything before it in the buffer has finished, which is the
	// moment every texture of the batch is complete
	_nativeBatchCommandBuffer->encodeSignalEvent(_nativeTimeline.get(), _batchValue);
	_nativeBatchCommandBuffer->commit();

	_nativeLastCommandBuffer = std::move(_nativeBatchCommandBuffer);
	++_batchValue;
}

bool MetalUploadQueue::IsComplete(const UploadTicket ticket) const {
	// One read of a value the GPU writes: no lock, no wait. A queue that holds no timeline has reached only 0
	const u64 reached = _nativeTimeline ? _nativeTimeline->signaledValue() : 0;
	return ticket.value <= reached;
}

MTL::CommandBuffer* MetalUploadQueue::_GetBatchCommandBuffer() {
	if (_nativeBatchCommandBuffer)
		return _nativeBatchCommandBuffer.get();

	// Autoreleased by the queue, so retained: the batch stays open until the next Submit, well past the pool of the
	// upload that opened it
	_nativeBatchCommandBuffer = NS::RetainPtr(_nativeCommandQueue->commandBuffer());
	if (not _nativeBatchCommandBuffer) [[unlikely]] {
		constexpr auto error = "MetalUploadQueue::_GetBatchCommandBuffer: The queue handed back no command buffer!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	_nativeBatchCommandBuffer->setLabel(NS::String::string("UploadBatch", NS::UTF8StringEncoding));
	return _nativeBatchCommandBuffer.get();
}

}
