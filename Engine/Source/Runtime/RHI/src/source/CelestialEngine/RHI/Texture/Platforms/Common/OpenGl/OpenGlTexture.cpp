//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Texture/Common/OpenGl
// File: OpenGlTexture.cpp
// Created by: Catalin Chirosca
// Created: 2026-09-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-09
//

#include "CelestialEngine/RHI/Texture/Platforms/Common/OpenGl/OpenGlTexture.hpp"
#include "CelestialEngine/RHI/Conversion/Platforms/Common/OpenGl/OpenGlConversion.hpp"
#include "CelestialEngine/Tools/Tools.hpp"

#include <span>
#include <glad/glad.h>

#include <stdexcept>
#include <utility>


namespace CE::RHI {

OpenGlTexture::OpenGlTexture(const TextureDescriptor& descriptor):
	_width(descriptor.width), _height(descriptor.height), _mipLevelCount(descriptor.mipLevelCount),
_format(descriptor.format), _usage(descriptor.usage) {
	const auto [internalFormat, format, type] = ToOpenGl(_format);
	if (internalFormat == 0 or _width == 0 or _height == 0) [[unlikely]] {
		constexpr auto error = "OpenGlTexture::OpenGlTexture: Unsupported format, or a zero-sized texture!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	if (not descriptor.IsEmptyOrValidInitialData()) [[unlikely]] {
		const auto error = std::format("OpenGlTexture::OpenGlTexture: {} bytes of initial data do not fill a {}x{} {} texture!",
			descriptor.initialData.size(), _width, _height, _format);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	if (not descriptor.IsValidMipLevelCount()) [[unlikely]] {
		const auto error = std::format("OpenGlTexture::OpenGlTexture: {} mip levels for a {}x{} texture{}!", _mipLevelCount, _width,
			_height, descriptor.initialData.empty() ? " without initial data" : "");
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	if (not descriptor.IsValidBlockCompressedUse()) [[unlikely]] {
		const auto error = std::format("OpenGlTexture::OpenGlTexture: A {} texture needs every level in its data, and cannot be rendered into!", _format);
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	glGenTextures(1, &_nativeTexture);
	glBindTexture(GL_TEXTURE_2D, _nativeTexture);

	// Rows arrive tightly packed. GL assumes 4-byte aligned rows by default, which a three-texel R8 row is not; the
	// default is put back afterwards because the unpack state is global and the ImGui backend uploads after us
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	// One call per level the data brings - level 0 alone, or the whole chain of a baked texture - each read where the
	// levels above it end. Without data, level 0 is allocated and left undefined: a render target
	const bool hasInitialData = not descriptor.initialData.empty();
	const bool isBlockCompressed = Types::IsBlockCompressed(_format);
	for (u32 level = 0; level < descriptor.GetInitialDataLevelCount(); ++level) {
		const auto levelWidth = static_cast<GLsizei>(GetMipLevelExtent(_width, level));
		const auto levelHeight = static_cast<GLsizei>(GetMipLevelExtent(_height, level));
		const void* const pixels = hasInitialData ? descriptor.initialData.data() + GetMipChainByteSize(_width, _height, _format, level) : nullptr;

		// Blocks are copied as they are, so the call takes their byte count instead of a format and a type to convert
		// from. The size is still the level's in texels: GL works out the blocks itself, and checks the count against it
		if (isBlockCompressed) {
			const auto byteSize = static_cast<GLsizei>(GetImageByteSize(static_cast<u32>(levelWidth), static_cast<u32>(levelHeight), _format));
			glCompressedTexImage2D(GL_TEXTURE_2D, static_cast<GLint>(level), static_cast<GLenum>(internalFormat), levelWidth, levelHeight, 0, byteSize, pixels);
		}
		else {
			glTexImage2D(GL_TEXTURE_2D, static_cast<GLint>(level), internalFormat, levelWidth, levelHeight, 0, format, type, pixels);
		}

	}

	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

	// The levels the texture has, and no more: GL's default MAX_LEVEL is 1000, and a mipmapped filter on a texture
	// missing any level up to it makes the texture incomplete - it then samples black, with no error reported
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(_mipLevelCount - 1));

	// After MAX_LEVEL, which is where glGenerateMipmap stops: every level below 0 is a box-filtered half of the one
	// above it, computed by the driver
	if (descriptor.NeedsMipGeneration())
		glGenerateMipmap(GL_TEXTURE_2D);

	// No filtering, no wrapping: see the class comment
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glBindTexture(GL_TEXTURE_2D, 0);
}

OpenGlTexture::OpenGlTexture(OpenGlTexture&& other) noexcept:
	_nativeTexture(std::exchange(other._nativeTexture, 0)), _width(other._width), _height(other._height),
	_mipLevelCount(other._mipLevelCount), _format(other._format), _usage(other._usage) {}

OpenGlTexture::~OpenGlTexture() {
	if (_nativeTexture != 0)
		glDeleteTextures(1, &_nativeTexture);
}

OpenGlTexture& OpenGlTexture::operator = (OpenGlTexture&& other) noexcept {
	if (this == &other)
		return *this;

	if (_nativeTexture != 0)
		glDeleteTextures(1, &_nativeTexture);

	_nativeTexture = std::exchange(other._nativeTexture, 0);
	_width = other._width;
	_height = other._height;
	_mipLevelCount = other._mipLevelCount;
	_format = other._format;
	_usage = other._usage;

	return *this;
}

}
