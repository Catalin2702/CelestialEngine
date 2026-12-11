//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Conversion/Platforms/Common/OpenGl
// File: OpenGlConversion.cpp
// Created by: Catalin Chirosca
// Created: 2026-03-24
// Updated by: Catalin Chirosca
// Updated: 2026-12-11
//

#include "CelestialEngine/RHI/Conversion/Platforms/Common/OpenGl/OpenGlConversion.hpp"

#include <glad/glad.h>


static_assert(std::is_same_v<GLint, i32>, "Glad changed the type of GLint; the declaration of GlFormat attributes must follow!");
static_assert(std::is_same_v<GLenum, u32>, "Glad changed the type of GLenum; the declaration of GlFormat attributes must follow!");

namespace CE::RHI {

using namespace Types;

namespace {

// The S3TC formats come from extensions (EXT_texture_compression_s3tc, and EXT_texture_sRGB for the sRGB one) that
// never became core, so glad, generated for the core profile, has no name for them. The values are the extensions'; the
// names are not GL_*, which a glad generated with those extensions would turn into macros
constexpr GLenum GlCompressedRgbaS3tcDxt5 = 0x83F3;
constexpr GLenum GlCompressedSrgbAlphaS3tcDxt5 = 0x8C4F;
// ASTC LDR comes from KHR_texture_compression_astc_ldr, an extension few desktop drivers expose (macOS's none),
// never core in desktop GL: the same story, the same kind of name
constexpr GLenum GlCompressedRgbaAstc4x4 = 0x93B0;
constexpr GLenum GlCompressedSrgb8Alpha8Astc4x4 = 0x93D0;

}

int ToInt(BufferBit bit) {
	return static_cast<int>(bit);
}

GlFormat ToOpenGl(const PixelFormat pixelFormat) {
	switch (pixelFormat) {
		case PixelFormat::RGBA8Unorm: return {.internalFormat = GL_RGBA8, .format = GL_RGBA, .type = GL_UNSIGNED_BYTE};
		case PixelFormat::RGBA8UnormSrgb:
			return {.internalFormat = GL_SRGB8_ALPHA8, .format = GL_RGBA, .type = GL_UNSIGNED_BYTE};

			// GL has no BGRA internal format: the swizzle is a transfer-time thing, and the storage is RGBA8 either way
		case PixelFormat::BGRA8Unorm: return {.internalFormat = GL_RGBA8, .format = GL_BGRA, .type = GL_UNSIGNED_BYTE};
		case PixelFormat::BGRA8UnormSrgb: return {.internalFormat = GL_SRGB8_ALPHA8, .format = GL_BGRA, .type = GL_UNSIGNED_BYTE};

		case PixelFormat::RGBA16Float: return {.internalFormat = GL_RGBA16F, .format = GL_RGBA, .type = GL_HALF_FLOAT};
		case PixelFormat::Depth32Float: return {.internalFormat = GL_DEPTH_COMPONENT32F, .format = GL_DEPTH_COMPONENT, .type = GL_FLOAT};

		// Blocks are uploaded with glCompressedTexImage2D, which takes the internal format alone: there is no texel
		// format or type to convert from, the bytes are already the GPU's. BC3 is DXT5 by its older name; BC7 is
		// BPTC, core since 4.2, which is why macOS's 4.1 refuses it
		case PixelFormat::BC3RGBAUnorm: return {.internalFormat = GlCompressedRgbaS3tcDxt5, .format = 0, .type = 0};
		case PixelFormat::BC3RGBAUnormSrgb: return {.internalFormat = GlCompressedSrgbAlphaS3tcDxt5, .format = 0, .type = 0};
		case PixelFormat::BC7RGBAUnorm: return {.internalFormat = GL_COMPRESSED_RGBA_BPTC_UNORM, .format = 0, .type = 0};
		case PixelFormat::BC7RGBAUnormSrgb: return {.internalFormat = GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM, .format = 0, .type = 0};
		case PixelFormat::ASTC4x4RGBAUnorm: return {.internalFormat = GlCompressedRgbaAstc4x4, .format = 0, .type = 0};
		case PixelFormat::ASTC4x4RGBAUnormSrgb: return {.internalFormat = GlCompressedSrgb8Alpha8Astc4x4, .format = 0, .type = 0};

		default: return {.internalFormat = 0, .format = 0, .type = 0};
	}
}

u32 ToOpenGl(const BlendFactor blendFactor) {
	switch (blendFactor) {
		default:
		case BlendFactor::Zero: return GL_ZERO;
		case BlendFactor::One: return GL_ONE;
		case BlendFactor::SrcColor: return GL_SRC_COLOR;
		case BlendFactor::OneMinusSrcColor: return GL_ONE_MINUS_SRC_COLOR;
		case BlendFactor::DstColor: return GL_DST_COLOR;
		case BlendFactor::OneMinusDstColor: return GL_ONE_MINUS_DST_COLOR;
		case BlendFactor::SrcAlpha: return GL_SRC_ALPHA;
		case BlendFactor::OneMinusSrcAlpha: return GL_ONE_MINUS_SRC_ALPHA;
		case BlendFactor::DstAlpha: return GL_DST_ALPHA;
		case BlendFactor::OneMinusDstAlpha: return GL_ONE_MINUS_DST_ALPHA;
		case BlendFactor::ConstantColor: return GL_CONSTANT_COLOR;
		case BlendFactor::OneMinusConstantColor: return GL_ONE_MINUS_CONSTANT_COLOR;
		case BlendFactor::ConstantAlpha: return GL_CONSTANT_ALPHA;
		case BlendFactor::OneMinusConstantAlpha: return GL_ONE_MINUS_CONSTANT_ALPHA;
		case BlendFactor::SrcAlphaSaturated: return GL_SRC_ALPHA_SATURATE;
	}
}

u32 ToOpenGl(const CompareFunc compareFunc) {
	switch (compareFunc) {
		default:
		case CompareFunc::Never: return GL_NEVER;
		case CompareFunc::Less: return GL_LESS;
		case CompareFunc::Greater: return GL_GREATER;
		case CompareFunc::Equal: return GL_EQUAL;
		case CompareFunc::NotEqual: return GL_NOTEQUAL;
		case CompareFunc::LessEqual: return GL_LEQUAL;
		case CompareFunc::GreaterEqual: return GL_GEQUAL;
		case CompareFunc::Always: return GL_ALWAYS;
	}
}

u32 ToOpenGl(const CullMode cullMode) {
	switch (cullMode) {
		case CullMode::Front: return GL_FRONT;
		// None names no face: the caller disables culling instead of passing this to glCullFace
		case CullMode::None:
		case CullMode::Back:
		default:
			return GL_BACK;
	}
}

u32 ToOpenGl(const FrontFace frontFace) {
	switch (frontFace) {
		case FrontFace::Clockwise: return GL_CW;
		case FrontFace::CounterClockwise:
		default:
			return GL_CCW;
	}
}

u32 ToOpenGl(const PrimitiveTopology topology) {
	switch (topology) {
		case PrimitiveTopology::PointList: return GL_POINTS;
		case PrimitiveTopology::LineList: return GL_LINES;
		case PrimitiveTopology::LineStrip: return GL_LINE_STRIP;
		case PrimitiveTopology::TriangleStrip: return GL_TRIANGLE_STRIP;
		case PrimitiveTopology::TriangleList:
		default:
			return GL_TRIANGLES;
	}
}

u32 ToOpenGl(const FilterMode filterMode) {
	switch (filterMode) {
		case FilterMode::Nearest: return GL_NEAREST;
		case FilterMode::Linear:
		default:
			return GL_LINEAR; // The default filter, as on Metal: never 0, which glSamplerParameteri rejects
	}
}

u32 ToOpenGl(const AddressMode addressMode) {
	switch (addressMode) {
		case AddressMode::Repeat: return GL_REPEAT;
		case AddressMode::MirrorRepeat: return GL_MIRRORED_REPEAT;
		case AddressMode::ClampToEdge:
		default:
			return GL_CLAMP_TO_EDGE; // The default address mode, as on Metal
	}
}

u32 ToOpenGlMinFilter(Types::FilterMode minFilter, Types::MipFilter mipFilter) {
	const bool linear = minFilter != FilterMode::Nearest;

	switch (mipFilter) {
		case MipFilter::None: return linear ? GL_LINEAR : GL_NEAREST;
		case MipFilter::Nearest: return linear ? GL_LINEAR_MIPMAP_NEAREST : GL_NEAREST_MIPMAP_NEAREST;
		case MipFilter::Linear:
		default:
			return linear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR; // The default, as on Metal
	}
}

int ToOpenGlShaderType(const ShaderType type) {
	switch (type) {
		case ShaderType::Vertex:
			return GL_VERTEX_SHADER;
		case ShaderType::Fragment:
			return GL_FRAGMENT_SHADER;
		default:
			return -1; // Invalid shader type
	}
}

}
