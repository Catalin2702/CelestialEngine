//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Buffer/Platforms/Mac/Metal
// File: MetalBuffer.cpp
// Created by: Catalin Chirosca
// Created: 2026-09-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#include "CelestialEngine/RHI/Buffer/Platforms/Mac/Metal/MetalBuffer.hpp"
#include "CelestialEngine/Tools/Tools.hpp"

#include <Metal/Metal.hpp>

#include <format>
#include <stdexcept>
#include <utility>


namespace CE::RHI {

namespace {

constexpr u32 F32_SIZE = sizeof(f32);
constexpr u32 U32_SIZE = sizeof(u32);

/**
 * @brief Creates a shared-storage buffer and copies the data into it
 * @param nativeDevice The device to allocate on
 * @param data The bytes to copy
 * @param sizeInBytes How many
 * @param what What the buffer is for, in the error messages
 * @return NS::SharedPtr<MTL::Buffer> The buffer; throws when it cannot be created
 */
NS::SharedPtr<MTL::Buffer> MakeSharedBuffer(MTL::Device* nativeDevice, const void* data, const std::size_t sizeInBytes, std::string_view what) {
	if (not nativeDevice) [[unlikely]] {
		const auto error = std::format("MakeSharedBuffer: The {} was given no device to allocate on!", what);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	if (sizeInBytes == 0 or not data) [[unlikely]] {
		const auto error = std::format("MakeSharedBuffer: The {} was given no data. Metal has no zero-sized buffers!", what);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	auto buffer = NS::TransferPtr(nativeDevice->newBuffer(data, sizeInBytes, MTL::ResourceStorageModeShared));
	if (not buffer) [[unlikely]] {
		const auto error = std::format("MakeSharedBuffer: The device refused a {}-byte allocation for the {}!", sizeInBytes, what);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	return buffer;
}

}

#pragma region MetalVertexBuffer

MetalVertexBuffer::MetalVertexBuffer(MTL::Device* nativeDevice, const f32* vertices, const std::size_t count, BufferLayout layout):
	_vertexBufferLayout(std::move(layout)), _sizeInBytes(count * F32_SIZE) {
	_nativeBuffer = MakeSharedBuffer(nativeDevice, vertices, _sizeInBytes, "MetalVertexBuffer");
}

MetalVertexBuffer::MetalVertexBuffer(MTL::Device* nativeDevice, const f32* vertices, const std::size_t count, BufferLayout&& layout):
	_vertexBufferLayout(std::move(layout)), _sizeInBytes(count * F32_SIZE) {
	_nativeBuffer = MakeSharedBuffer(nativeDevice, vertices, _sizeInBytes, "MetalVertexBuffer");
}

MetalVertexBuffer::~MetalVertexBuffer() = default;

u32 MetalVertexBuffer::BindLayout(const u32 firstAttributeIndex) const {
	// Nothing to record: see the note in the header. The count is still truthful, so a caller walking several buffers
	// keeps handing out the right slots
	return firstAttributeIndex + static_cast<u32>(_vertexBufferLayout.GetElements().size());
}

#pragma endregion

#pragma region MetalIndexBuffer

MetalIndexBuffer::MetalIndexBuffer(MTL::Device* nativeDevice, const u32* indices, const std::size_t count): _count(count) {
	_nativeBuffer = MakeSharedBuffer(nativeDevice, indices, count * U32_SIZE, "MetalIndexBuffer");
}

#pragma endregion

}
