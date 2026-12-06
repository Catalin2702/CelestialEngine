//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Texture/Common/OpenGl
// File: OpenGlTexture.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_RHI_TEXTURE_OPENGLTEXTURE_HPP
#define CE_RHI_TEXTURE_OPENGLTEXTURE_HPP

#include "CelestialEngine/RHI/Texture/I_Texture.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"


namespace CE::RHI {

/**
 * @class OpenGlTexture
 * @brief A GL texture object: a render target allocated empty, or an image uploaded at creation
 * @details One glTexImage2D either way, with a null pointer for a render target and the descriptor's texels for an
 *			image; with more than one level, glGenerateMipmap then builds the rest of the chain from it. The filters
 *			stay nearest and the wrap clamp, which is what the composite's texelFetch wants; a draw that samples binds
 *			an OpenGlSampler, and a sampler object bound to the unit overrides these parameters
 */
class CE_RHI_API OpenGlTexture: public I_TextureBase<Types::GraphicsApi::OpenGL> {
public:
	/**
	 * @brief Creates the GL texture, uploads the initial data and builds the mip chain when asked
	 * @param descriptor Size, format, usage, mip levels and initial data
	 */
	explicit OpenGlTexture(const TextureDescriptor& descriptor);

	OpenGlTexture(const OpenGlTexture&) = delete;
	/**
	 * @brief Takes the GL texture over; the moved-from one holds none
	 * @param other The OpenGlTexture to move from
	 */
	OpenGlTexture(OpenGlTexture&& other) noexcept;

	/**
	 * @brief Deletes the GL texture
	 */
	~OpenGlTexture() override;

public:
	OpenGlTexture& operator = (const OpenGlTexture&) = delete;
	/**
	 * @brief Releases the GL texture this one holds, then takes the other's over
	 * @return OpenGlTexture& This texture
	 */
	OpenGlTexture& operator = (OpenGlTexture&&) noexcept;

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

	/**
	 * @brief The GL name of the texture
	 * @return u32 The texture object
	 */
	[[nodiscard]] u32 GetTexture() const { return _nativeTexture; }

private:
	u32 _nativeTexture = 0;

	u32 _width;
	u32 _height;
	u32 _mipLevelCount;

	Types::PixelFormat _format;
	Types::TextureUsage _usage;
};

}

#endif //CE_RHI_TEXTURE_OPENGLTEXTURE_HPP
