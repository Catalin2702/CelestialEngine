//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Upload/Platforms/Mac/Metal
// File: MetalUploadQueue.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include "CelestialEngine/RHI/Upload/Platforms/Mac/Metal/MetalUploadQueue.hpp"
#include "CelestialEngine/RHI/Conversion/Platforms/Mac/Metal/MetalConversion.hpp"
#include "CelestialEngine/RHI/Texture/Platforms/Mac/Metal/MetalTexture.hpp"
#include "CelestialEngine/IO/FileSystem/FileSystem.hpp"
#include "CelestialEngine/Native/Platforms/Apple/MetalCpp/Foundation/NsAutoreleasePool.hpp"
#include "CelestialEngine/Tools/Log/Log.hpp"

#include <Metal/Metal.hpp>

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>


namespace CE::RHI {

namespace {

/**
 * @brief The one I/O command queue of the process, created the first time it is asked for and kept until the end
 * @param nativeDevice The device, read by the first call only: Apple Silicon has one GPU, so it is always the same
 * @return NS::SharedPtr<MTL::IOCommandQueue> The queue, or null when Metal refuses one (logged)
 * @details Metal does not give back an I/O queue that has done work: once about fifteen of them have loaded something,
 *			the next ones accept commands and never run them. One is all an engine needs - its one device has one
 *			upload queue. Tests build an upload queue per case, which is how the limit showed: they share this one.
 *			Serial, so its command buffers complete in the order they were committed
 */
NS::SharedPtr<MTL::IOCommandQueue> GetIoCommandQueue(MTL::Device* nativeDevice) {
	static const auto queue{[nativeDevice]() -> NS::SharedPtr<MTL::IOCommandQueue> {
		const Native::NsAutoreleasePool autoreleasePool;

		const auto descriptor{NS::TransferPtr(MTL::IOCommandQueueDescriptor::alloc()->init())};
		descriptor->setType(MTL::IOCommandQueueTypeSerial);
		descriptor->setPriority(MTL::IOPriorityNormal);

		NS::Error* error{nullptr};
		auto created{NS::TransferPtr(nativeDevice->newIOCommandQueue(descriptor.get(), &error))};
		if (not created) [[unlikely]] {
			CE_CORE_WARN("MetalUploadQueue: No MTL::IOCommandQueue ({}): textures will not load from files",
					error ? error->localizedDescription()->utf8String() : "no reason given");
			return {};
		}

		created->setLabel(NS::String::string("UploadIoQueue", NS::UTF8StringEncoding));
		return created;
	}()};

	return queue;
}

}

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

	// The process's one I/O queue, and an event of this queue's own: the I/O half of each batch signals it. Without
	// either, file uploads are off and everything else works as before
	_nativeIoCommandQueue = GetIoCommandQueue(_nativeDevice);
	_nativeIoTimeline = NS::TransferPtr(_nativeDevice->newSharedEvent());
	if (not _nativeIoCommandQueue or not _nativeIoTimeline) [[unlikely]] {
		_nativeIoCommandQueue.reset();
		_nativeIoTimeline.reset();
		return;
	}

	_nativeIoTimeline->setLabel(NS::String::string("UploadIoTimeline", NS::UTF8StringEncoding));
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
	const Native::NsAutoreleasePool autoreleasePool;

	auto nativeTexture = _CreatePrivateTexture(descriptor);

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

TextureUpload MetalUploadQueue::UploadTextureFromFile(const TextureDescriptor& descriptor, const TextureFileSource& source) {
	assert(_nativeCommandQueue and "MetalUploadQueue: The queue was moved from, or never built!");

	if (not SupportsFileUploads()) [[unlikely]] {
		constexpr auto error = "MetalUploadQueue::UploadTextureFromFile: This queue has no MTL::IOCommandQueue!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	if (not source.IsValidFor(descriptor)) [[unlikely]] {
		const auto error = std::format("MetalUploadQueue::UploadTextureFromFile: {} levels of '{}' cannot make a {}x{} {} texture of {} levels!",
			source.levels.size(), source.virtualPath, descriptor.width, descriptor.height, descriptor.format, descriptor.mipLevelCount);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	// Metal opens the file itself: it needs the operating system's path, the one case ToNativePath exists for
	const auto nativePath = IO::FileSystem::ToNativePath(source.virtualPath);
	if (not nativePath) [[unlikely]] {
		const auto error = std::format("MetalUploadQueue::UploadTextureFromFile: Cannot resolve '{}' ({})", source.virtualPath, nativePath.error());
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	// Every level has to be inside the file. The GPU does not check it: a load past the end completes as if nothing were
	// wrong, and the texture keeps whatever its memory held. A stat is cheap, and the only moment to say so is now
	std::error_code sizeError;
	const u64 fileSize = std::filesystem::file_size(*nativePath, sizeError);
	const bool levelsInside = not sizeError and std::ranges::all_of(
		source.levels,
		[fileSize](const TextureFileLevel& level)
			{ return level.offset <= fileSize and level.size <= fileSize - level.offset; }
	);
	if (not levelsInside) [[unlikely]] {
		const auto error = sizeError
			? std::format("MetalUploadQueue::UploadTextureFromFile: Cannot open '{}' ({})", source.virtualPath, sizeError.message())
			: std::format("MetalUploadQueue::UploadTextureFromFile: '{}' is {} bytes, shorter than its levels!", source.virtualPath, fileSize);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	const Native::NsAutoreleasePool autoreleasePool;

	const auto url = NS::URL::fileURLWithPath(NS::String::string(nativePath->c_str(), NS::UTF8StringEncoding));
	NS::Error* fileError = nullptr;
	auto file = NS::TransferPtr(_nativeDevice->newIOFileHandle(url, &fileError));
	if (not file) [[unlikely]] {
		const auto error = std::format("MetalUploadQueue::UploadTextureFromFile: Cannot open '{}' ({})", source.virtualPath,
			fileError ? fileError->localizedDescription()->utf8String() : "no reason given");
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	auto nativeTexture = _CreatePrivateTexture(descriptor);

	// One load per level, straight from where the file keeps it: rows of blocks, as tightly packed as UploadTexture's
	// staging buffer, so the same row and image sizes describe them. The loads of one buffer run side by side
	MTL::IOCommandBuffer* const ioCommandBuffer = _GetIoBatchCommandBuffer();
	for (u32 level = 0; level < descriptor.mipLevelCount; ++level) {
		const u32 levelWidth = GetMipLevelExtent(descriptor.width, level);
		const u32 levelHeight = GetMipLevelExtent(descriptor.height, level);

		ioCommandBuffer->loadTexture(nativeTexture.get(), 0, level, MTL::Size::Make(levelWidth, levelHeight, 1),
			GetRowByteSize(levelWidth, descriptor.format), GetImageByteSize(levelWidth, levelHeight, descriptor.format),
			MTL::Origin::Make(0, 0, 0), file.get(), source.levels[level].offset
		);
	}

	_nativeIoBatchFiles.push_back(std::move(file));

	return {
		.texture = std::make_shared<MetalTexture>(std::move(nativeTexture), descriptor),
		.ticket = {
			.value = _batchValue,
		},
	};
}


void MetalUploadQueue::Submit() {
	// A batch of file loads alone opens its command buffer here, in _SubmitIoBatch, and Metal hands it back
	// autoreleased: Submit runs in the frame's pool, but also from the destructor and from tests, outside any
	const Native::NsAutoreleasePool autoreleasePool;

	_SubmitIoBatch();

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

NS::SharedPtr<MTL::Texture> MetalUploadQueue::_CreatePrivateTexture(const TextureDescriptor& descriptor) const {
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
		const auto error = std::format("MetalUploadQueue::_CreatePrivateTexture: Could not allocate a {}x{} texture!", descriptor.width, descriptor.height);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	if (not descriptor.debugName.empty()) {
		// NS::String::string reads up to a NUL, which a string_view does not promise: copy it into one that does
		const std::string label{descriptor.debugName};
		nativeTexture->setLabel(NS::String::string(label.c_str(), NS::UTF8StringEncoding));
	}

	return nativeTexture;
}

void MetalUploadQueue::_SubmitIoBatch() {
	if (not _nativeIoBatchCommandBuffer)
		return;

	// The handler runs on a thread of Metal's once the loads are over, and keeps the files open until then. A buffer that
	// fails - a read error of the disk, a cancellation - stops before its signal, and the batch's command buffer would
	// wait for it forever, the whole queue behind it: the handler signals the event from the CPU instead, after saying
	// why. The texture of such a batch holds what its memory held
	_nativeIoBatchCommandBuffer->addCompletedHandler(
		[files = std::move(_nativeIoBatchFiles), timeline = _nativeIoTimeline, value = _batchValue]
		(MTL::IOCommandBuffer* buffer) {
			if (buffer->status() == MTL::IOStatusComplete)
				return;

			const NS::Error* error = buffer->error();
			CE_CORE_ERROR("MetalUploadQueue::_SubmitIoBatch: A texture could not be loaded from its file ({})", error ? error->localizedDescription()->utf8String() : "no reason given");
			if (timeline->signaledValue() < value)
				timeline->setSignaledValue(value);
		}
	);
	_nativeIoBatchFiles.clear();

	// The I/O half of the batch signals its own event, and the batch's command buffer waits for it before its signal of
	// the timeline: the ticket is complete only once both halves are
	_nativeIoBatchCommandBuffer->signalEvent(_nativeIoTimeline.get(), _batchValue);
	_nativeIoBatchCommandBuffer->commit();
	_nativeIoBatchCommandBuffer.reset();

	_GetBatchCommandBuffer()->encodeWait(_nativeIoTimeline.get(), _batchValue);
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

MTL::IOCommandBuffer* MetalUploadQueue::_GetIoBatchCommandBuffer() {
	if (_nativeIoBatchCommandBuffer)
		return _nativeIoBatchCommandBuffer.get();

	_nativeIoBatchCommandBuffer = NS::RetainPtr(_nativeIoCommandQueue->commandBuffer());
	if (not _nativeIoBatchCommandBuffer) [[unlikely]] {
		constexpr auto error = "MetalUploadQueue::_GetIoBatchCommandBuffer: The I/O queue handed back no command buffer!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	_nativeIoBatchCommandBuffer->setLabel(NS::String::string("UploadIoBatch", NS::UTF8StringEncoding));
	return _nativeIoBatchCommandBuffer.get();
}

}
