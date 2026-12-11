//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Texture/Platforms/Mac/Metal
// File: MetalTexture.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-11
//

#pragma once

#ifndef CE_RHI_TEXTURE_METALTEXTURE_HPP
#define CE_RHI_TEXTURE_METALTEXTURE_HPP

#include "CelestialEngine/RHI/Texture/I_Texture.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <Foundation/Foundation.hpp>

namespace MTL {
class CommandQueue;
class Device;
class Texture;
}

/**
 * @class MetalTexture
 * @brief An MTL::Texture: private for what the GPU fills, CPU-visible for an image uploaded at creation
 * @details Private whenever nothing is uploaded: shared would mean the CPU could map it, and nothing ever wants to.
 *			Private is what lets the driver pick the layout the GPU reads fastest, which for a render target read back
 *			by a full-screen pass is the whole point. A texture created with initial data cannot be private - the CPU
 *			writes it - so it is shared: on Apple Silicon CPU and GPU address the same memory, and the CPU writes the
 *			very bytes the GPU samples.
 *
 *			A mip chain is built by the GPU, with a blit command buffer committed to the device's queue before the
 *			constructor returns: every frame's command buffer is committed to that same queue later, and a queue runs
 *			its buffers in commit order, so no draw can sample the texture before its levels exist
 */
namespace CE::RHI {

class CE_RHI_API MetalTexture: public I_TextureBase<Types::GraphicsApi::Metal> {
public:
	/**
	 * @brief Allocates the texture described by the descriptor
	 * @details Throws std::runtime_error when the allocation fails - at render-target sizes that only happens when the
	 *			device is out of memory - when the initial data does not fill the texture exactly, or when the mip count
	 *			is not one the texture can have. The queue is only used for a mip chain
	 */
	MetalTexture(MTL::Device* nativeDevice, MTL::CommandQueue* nativeCommandQueue, const TextureDescriptor& descriptor);

	/**
	 * @brief Wraps a texture someone else allocated and fills: the upload queue, which needs it private
	 * @param nativeTexture The texture; this object shares its ownership
	 * @param descriptor What the texture was allocated with. Its initial data is not read: delivering it is the
	 *			copy's job, not this object's
	 */
	MetalTexture(NS::SharedPtr<MTL::Texture> nativeTexture, const TextureDescriptor& descriptor);

	MetalTexture(const MetalTexture&) = delete;
	MetalTexture(MetalTexture&&) noexcept = default;

	/**
	 * @brief Out of line because NS::SharedPtr has to see the full MTL::Texture to release it
	 */
	~MetalTexture() override;

public:
	MetalTexture& operator = (const MetalTexture&) = delete;
	MetalTexture& operator = (MetalTexture&&) noexcept = default;

public:
	/**
	 * @brief The width
	 * @return u32 The width of mip level 0, in pixels
	 */
	[[nodiscard]] u32 GetWidth() const override { return _width; }
	/**
	 * @brief The height
	 * @return u32 The height of mip level 0, in pixels
	 */
	[[nodiscard]] u32 GetHeight() const override { return _height; }
	/**
	 * @brief The size
	 * @return std::pair<u32, u32> Width and height of mip level 0, in pixels
	 */
	[[nodiscard]] std::pair<u32, u32> GetSize() const override { return {_width, _height}; }
	/**
	 * @brief The pixel format
	 * @return Types::PixelFormat The format
	 */
	[[nodiscard]] Types::PixelFormat GetFormat() const override { return _format; }
	/**
	 * @brief What the texture can be used for
	 * @return Types::TextureUsage The usage flags
	 */
	[[nodiscard]] Types::TextureUsage GetUsage() const override { return _usage; }
	/**
	 * @brief How many mip levels the texture has
	 * @return u32 The level count
	 */
	[[nodiscard]] u32 GetMipLevelCount() const override { return _mipLevelCount; }

public:
	/**
	 * @brief The Metal texture
	 * @return MTL::Texture* The texture; owned by this object
	 */
	[[nodiscard]] MTL::Texture* GetTexture() const { return _nativeTexture.get(); }

private:
	/**
	 * @brief Encodes and commits the blit that fills levels 1 and up from level 0. Does not wait for it: see the class comment
	 */
	void _GenerateMipmaps(MTL::CommandQueue* nativeCommandQueue) const;

private:
	NS::SharedPtr<MTL::Texture> _nativeTexture;

	u32 _width = 0;
	u32 _height = 0;
	u32 _mipLevelCount = 1;

	Types::PixelFormat _format = Types::PixelFormat::None;
	Types::TextureUsage _usage = Types::TextureUsage::None;
};

}

#endif //CE_RHI_TEXTURE_METALTEXTURE_HPP
