//
// Module: CelestialEngine/Engine/Source/Runtime/Types/Render
// File: PixelFormat.cpp
// Created by: Catalin Chirosca
// Created: 2026-08-29
// Updated by: Catalin Chirosca
// Updated: 2026-12-11
//

#include "CelestialEngine/Types/Render/PixelFormat.hpp"


namespace CE::Types {

bool IsDepthFormat(const PixelFormat pixelFormat) {
	switch (pixelFormat) {
		case PixelFormat::Depth16Unorm:
		case PixelFormat::Depth32Float:
		case PixelFormat::Depth24UnormStencil8:
		case PixelFormat::Depth32FloatStencil8:
			return true;
		default:
			return false;
	}
}

bool HasStencil(const PixelFormat pixelFormat) {
	return pixelFormat == PixelFormat::Depth24UnormStencil8 or pixelFormat == PixelFormat::Depth32FloatStencil8;
}

u32 GetBytesPerPixel(const PixelFormat pixelFormat) {
	switch (pixelFormat) {
		case PixelFormat::None:
			return 0;

		case PixelFormat::R8Unorm:
			return 1;

		case PixelFormat::RG8Unorm:
		case PixelFormat::R16Float:
		case PixelFormat::Depth16Unorm:
			return 2;

		case PixelFormat::RGBA8Unorm:
		case PixelFormat::RGBA8UnormSrgb:
		case PixelFormat::BGRA8Unorm:
		case PixelFormat::BGRA8UnormSrgb:
		case PixelFormat::RG16Float:
		case PixelFormat::R32Float:
		case PixelFormat::RGB10A2Unorm:
		case PixelFormat::RG11B10Float:
		case PixelFormat::Depth32Float:
		case PixelFormat::Depth24UnormStencil8:
			return 4;

		// Depth32FloatStencil8 is padded to 8 bytes by the driver: depth and stencil live in separate planes, so the
		// footprint is the 4 bytes of depth plus a byte of stencil, rounded up
		case PixelFormat::Depth32FloatStencil8:
		case PixelFormat::RGBA16Float:
		case PixelFormat::RG32Float:
			return 8;

		case PixelFormat::RGBA32Float:
			return 16;

		// The block-compressed formats included: a texel of theirs has no size of its own (GetTexelBlock)
		default:
			return 0;
	}
}

bool IsBlockCompressed(const PixelFormat pixelFormat) {
	switch (pixelFormat) {
		case PixelFormat::BC3RGBAUnorm:
		case PixelFormat::BC3RGBAUnormSrgb:
		case PixelFormat::BC7RGBAUnorm:
		case PixelFormat::BC7RGBAUnormSrgb:
		case PixelFormat::ASTC4x4RGBAUnorm:
		case PixelFormat::ASTC4x4RGBAUnormSrgb:
			return true;
		default:
			return false;
	}
}

TexelBlock GetTexelBlock(const PixelFormat pixelFormat) {
	// BC3, BC7 and ASTC 4x4 alike: 4x4 texels in 128 bits. What differs is how the bits are spent, which only the GPU
	// reads. ASTC has larger footprints too (up to 12x12 in the same 128 bits); the engine names only 4x4, the one
	// UASTC turns into
	if (IsBlockCompressed(pixelFormat))
		return {
			.width = 4,
			.height = 4,
			.byteSize = 16,
		};

	return {
		.width = 1,
		.height = 1,
		.byteSize = GetBytesPerPixel(pixelFormat),
	};
}

bool IsSrgb(const PixelFormat pixelFormat) {
	switch (pixelFormat) {
		case PixelFormat::RGBA8UnormSrgb:
		case PixelFormat::BGRA8UnormSrgb:
		case PixelFormat::BC3RGBAUnormSrgb:
		case PixelFormat::BC7RGBAUnormSrgb:
		case PixelFormat::ASTC4x4RGBAUnormSrgb:
			return true;
		default:
			return false;
	}
}

PixelFormat WithSrgb(const PixelFormat pixelFormat) {
	switch (pixelFormat) {
		case PixelFormat::RGBA8Unorm: return PixelFormat::RGBA8UnormSrgb;
		case PixelFormat::BGRA8Unorm: return PixelFormat::BGRA8UnormSrgb;
		case PixelFormat::BC3RGBAUnorm: return PixelFormat::BC3RGBAUnormSrgb;
		case PixelFormat::BC7RGBAUnorm: return PixelFormat::BC7RGBAUnormSrgb;
		case PixelFormat::ASTC4x4RGBAUnorm: return PixelFormat::ASTC4x4RGBAUnormSrgb;
		default:
			return pixelFormat;
	}
}

PixelFormat WithoutSrgb(const PixelFormat pixelFormat) {
	switch (pixelFormat) {
		case PixelFormat::RGBA8UnormSrgb: return PixelFormat::RGBA8Unorm;
		case PixelFormat::BGRA8UnormSrgb: return PixelFormat::BGRA8Unorm;
		case PixelFormat::BC3RGBAUnormSrgb: return PixelFormat::BC3RGBAUnorm;
		case PixelFormat::BC7RGBAUnormSrgb: return PixelFormat::BC7RGBAUnorm;
		case PixelFormat::ASTC4x4RGBAUnormSrgb: return PixelFormat::ASTC4x4RGBAUnorm;
		default:
			return pixelFormat;
	}
}

}
