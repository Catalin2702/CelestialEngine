//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Texture/Platforms/Mac/Metal
// File: MetalTexture.cpp
// Created by: Catalin Chirosca
// Created: 2026-09-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-09
//

#include "CelestialEngine/RHI/Texture/Platforms/Mac/Metal/MetalTexture.hpp"
#include "CelestialEngine/RHI/Conversion/Platforms/Mac/Metal/MetalConversion.hpp"
#include "CelestialEngine/Tools/Tools.hpp"

#include <Metal/Metal.hpp>

#include <cassert>
#include <format>
#include <stdexcept>
#include <utility>

namespace CE::RHI {

MetalTexture::MetalTexture(MTL::Device* nativeDevice, MTL::CommandQueue* nativeCommandQueue, const TextureDescriptor& descriptor):
	_width(descriptor.width), _height(descriptor.height), _mipLevelCount(descriptor.mipLevelCount),
_format(descriptor.format), _usage(descriptor.usage) {
	if (not nativeDevice or _width == 0 or _height == 0) [[unlikely]] {
		constexpr auto error = "MetalTexture::MetalTexture: A texture needs a device and a non-zero size!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	if (not descriptor.IsEmptyOrValidInitialData()) [[unlikely]] {
		const auto error = std::format("MetalTexture::MetalTexture: {} bytes of initial data do not fill a {}x{} {} texture!",
			descriptor.initialData.size(), _width, _height, _format);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	// The queue is only needed to compute levels: a baked chain brings them all and is written by the CPU alone
	if (not descriptor.IsValidMipLevelCount() or (descriptor.NeedsMipGeneration() and not nativeCommandQueue)) [[unlikely]] {
		const auto error = std::format("MetalTexture::MetalTexture: {} mip levels for a {}x{} texture{}!", _mipLevelCount, _width,
			_height, descriptor.initialData.empty() ? " without initial data" : nativeCommandQueue ? "" : " without a command queue");
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	if (not descriptor.IsValidBlockCompressedUse()) [[unlikely]] {
		const auto error = std::format("MetalTexture::MetalTexture: A {} texture needs every level in its data, and cannot be rendered into!", _format);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	const bool hasInitialData = not descriptor.initialData.empty();

	// replaceRegion is a CPU write, and the CPU cannot reach private memory. Shared where CPU and GPU see the same
	// memory (Apple silicon); managed on a discrete GPU, where Metal keeps a CPU copy and mirrors it to the GPU
	auto storageMode = MTL::StorageModePrivate;
	if (hasInitialData)
		storageMode = nativeDevice->hasUnifiedMemory() ? MTL::StorageModeShared : MTL::StorageModeManaged;

	const auto textureDescriptor = NS::TransferPtr(MTL::TextureDescriptor::alloc()->init());
	textureDescriptor->setWidth(_width);
	textureDescriptor->setHeight(_height);
	textureDescriptor->setPixelFormat(ToMetal(_format));
	textureDescriptor->setUsage(ToMetal(_usage));
	textureDescriptor->setTextureType(MTL::TextureType2D);
	textureDescriptor->setMipmapLevelCount(_mipLevelCount);
	textureDescriptor->setStorageMode(storageMode);

	_nativeTexture = NS::TransferPtr(nativeDevice->newTexture(textureDescriptor.get()));
	if (not _nativeTexture) [[unlikely]] {
		const auto error = std::format("MetalTexture::MetalTexture: Could not allocate a {}x{} texture!", _width, _height);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	// Before the texture is handed out, so no command buffer can be reading it while it is written: the one moment a
	// CPU write needs no synchronisation with the frames in flight
	// Every level the data brings, each from where the levels above it end
	if (hasInitialData) {
		for (u32 level = 0; level < descriptor.GetInitialDataLevelCount(); ++level) {
			const u32 levelWidth = GetMipLevelExtent(_width, level);
			const u32 levelHeight = GetMipLevelExtent(_height, level);
			// A row of blocks, not of texels: for BC7 it covers four rows of the image
			const auto bytesPerRow = GetRowByteSize(levelWidth, _format);
			const std::byte* const levelData = descriptor.initialData.data() + GetMipChainByteSize(_width, _height, _format, level);

			_nativeTexture->replaceRegion(MTL::Region::Make2D(0, 0, levelWidth, levelHeight), level, levelData, bytesPerRow);
		}
	}

	// Level 0 is in place, so the rest of the chain can be computed from it
	if (descriptor.NeedsMipGeneration())
		_GenerateMipmaps(nativeCommandQueue);

	if (not descriptor.debugName.empty()) {
		// NS::String::string reads up to a NUL, which a string_view does not promise: copy it into one that does
		const std::string label{descriptor.debugName};
		_nativeTexture->setLabel(NS::String::string(label.c_str(), NS::UTF8StringEncoding));
	}
}
MetalTexture::MetalTexture(NS::SharedPtr<MTL::Texture> nativeTexture, const TextureDescriptor& descriptor):
	_nativeTexture(std::move(nativeTexture)), _width(descriptor.width), _height(descriptor.height),
	_mipLevelCount(descriptor.mipLevelCount), _format(descriptor.format), _usage(descriptor.usage)
{
	// Checked, not trusted: the getters answer from these fields, and a field that disagrees with the native texture
	// would size a viewport or a copy wrongly in a way no GPU error reports
	assert(_nativeTexture and "MetalTexture::MetalTexture: There is no texture to wrap!");
	assert(_nativeTexture->width() == _width and _nativeTexture->height() == _height and "MetalTexture::MetalTexture: The descriptor's size is not the texture's!");
	assert(_nativeTexture->mipmapLevelCount() == _mipLevelCount and "MetalTexture::MetalTexture: The descriptor's mip count is not the texture's!");
}

MetalTexture::~MetalTexture() = default;

void MetalTexture::_GenerateMipmaps(MTL::CommandQueue* nativeCommandQueue) const {
	// The command buffer and the encoder come back autoreleased, and a texture can be created outside the frame's pool
	// (a layer's OnAttach runs before the first Tick): this pool releases them when the function returns
	const auto autoreleasePool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());

	MTL::CommandBuffer* const commandBuffer = nativeCommandQueue->commandBuffer();
	if (not commandBuffer) [[unlikely]] {
		constexpr auto error = "MetalTexture::_GenerateMipmaps: The queue handed back no command buffer!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	MTL::BlitCommandEncoder* const blitEncoder = commandBuffer->blitCommandEncoder();
	blitEncoder->generateMipmaps(_nativeTexture.get());
	blitEncoder->endEncoding();

	// Not waited on: the frames that sample the texture are committed to this queue after it, and run after it
	commandBuffer->commit();
}

}
