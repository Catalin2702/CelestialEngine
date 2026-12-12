//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Conversion/Platforms/Common/OpenGl
// File: OpenGlConversionTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-08-13
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include <CelestialEngine/RHI/Conversion/Platforms/Common/OpenGl/OpenGlConversion.hpp>
#include <CelestialEngine/RHI/Texture/I_Sampler.hpp>

#include <glad/glad.h>
#include <gtest/gtest.h>

using namespace CE::RHI;
using namespace CE::Types;

namespace {

/**
 * @brief Test fixture for the OpenGL type mappings
 */
class OpenGlTypesTest: public ::testing::Test {};

}

/**
 * @brief Test that each buffer bit matches the OpenGL constant it stands for
 * @details The enum hard-codes the GL values so the render code can build clear masks without including glad in
 *			every header: if the two ever drift apart the frame would be cleared with the wrong buffers
 */
TEST_F(OpenGlTypesTest, BufferBit_MatchesTheOpenGlConstants) {
	EXPECT_EQ(ToInt(BufferBit::Color), GL_COLOR_BUFFER_BIT);
	EXPECT_EQ(ToInt(BufferBit::Depth), GL_DEPTH_BUFFER_BIT);
	EXPECT_EQ(ToInt(BufferBit::Stencil), GL_STENCIL_BUFFER_BIT);
}

/**
 * @brief Test that the buffer bits can be combined into a clear mask
 */
TEST_F(OpenGlTypesTest, BufferBit_CombinesIntoAClearMask) {
	const int mask = ToInt(BufferBit::Color) | ToInt(BufferBit::Depth);

	EXPECT_EQ(mask, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	EXPECT_TRUE(mask & GL_COLOR_BUFFER_BIT);
	EXPECT_FALSE(mask & GL_STENCIL_BUFFER_BIT);
}

// ============================================================================
// Shader Stage Mapping Tests
// ============================================================================

/**
 * @brief Test that the stages the OpenGL back-end compiles map onto their GL constants
 */
TEST_F(OpenGlTypesTest, ToOpenGlShaderType_MapsCompilableStages) {
	EXPECT_EQ(ToOpenGlShaderType(ShaderType::Vertex), GL_VERTEX_SHADER);
	EXPECT_EQ(ToOpenGlShaderType(ShaderType::Fragment), GL_FRAGMENT_SHADER);
}

/**
 * @brief Test that a stage without a GL mapping is reported as invalid
 */
TEST_F(OpenGlTypesTest, ToOpenGlShaderType_UnmappedStage_ReturnsInvalid) {
	EXPECT_EQ(ToOpenGlShaderType(ShaderType::Mesh), -1);
	EXPECT_EQ(ToOpenGlShaderType(ShaderType::Unknown), -1);
}

/**
 * @brief Test that the magnification filters map onto the GL filters, never onto a mipmapped one
 * @details Magnification always reads level 0, and GL_TEXTURE_MAG_FILTER rejects the *_MIPMAP_* values
 */
TEST_F(OpenGlTypesTest, ToOpenGl_MapsSamplerFilters) {
	EXPECT_EQ(ToOpenGl(FilterMode::Nearest), static_cast<u32>(GL_NEAREST));
	EXPECT_EQ(ToOpenGl(FilterMode::Linear), static_cast<u32>(GL_LINEAR));
}

/**
 * @brief Test that the address modes map onto the GL wrap modes
 */
TEST_F(OpenGlTypesTest, ToOpenGl_MapsSamplerAddressModes) {
	EXPECT_EQ(ToOpenGl(AddressMode::ClampToEdge), static_cast<u32>(GL_CLAMP_TO_EDGE));
	EXPECT_EQ(ToOpenGl(AddressMode::Repeat), static_cast<u32>(GL_REPEAT));
	EXPECT_EQ(ToOpenGl(AddressMode::MirrorRepeat), static_cast<u32>(GL_MIRRORED_REPEAT));
}

/**
 * @brief Test that an empty sampler descriptor converts to values glSamplerParameteri accepts
 * @details A field left out used to convert to 0: GL_INVALID_ENUM, and the sampler kept OpenGL's own mipmapped default
 *			filter. The default minification is now trilinear, which a one-level texture reads correctly because
 *			OpenGlTexture sets GL_TEXTURE_MAX_LEVEL to its last level
 */
TEST_F(OpenGlTypesTest, ToOpenGl_DefaultSamplerDescriptor_IsLinearAndClamped) {
	constexpr CE::RHI::SamplerDescriptor descriptor{};

	EXPECT_EQ(ToOpenGlMinFilter(descriptor.minFilter, descriptor.mipFilter), static_cast<u32>(GL_LINEAR_MIPMAP_LINEAR));
	EXPECT_EQ(ToOpenGl(descriptor.magFilter), static_cast<u32>(GL_LINEAR));
	EXPECT_EQ(ToOpenGl(descriptor.addressU), static_cast<u32>(GL_CLAMP_TO_EDGE));
	EXPECT_EQ(ToOpenGl(descriptor.addressV), static_cast<u32>(GL_CLAMP_TO_EDGE));
}

/**
 * @brief Test that the min filter and the mip filter fold into the one GL minification value
 * @details GL names them <inside a level>_MIPMAP_<between levels>; MipFilter::None is the plain filter
 */
TEST_F(OpenGlTypesTest, ToOpenGlMinFilter_FoldsTheMipFilterIn) {
	EXPECT_EQ(ToOpenGlMinFilter(FilterMode::Nearest, MipFilter::None), static_cast<u32>(GL_NEAREST));
	EXPECT_EQ(ToOpenGlMinFilter(FilterMode::Linear, MipFilter::None), static_cast<u32>(GL_LINEAR));
	EXPECT_EQ(ToOpenGlMinFilter(FilterMode::Nearest, MipFilter::Nearest), static_cast<u32>(GL_NEAREST_MIPMAP_NEAREST));
	EXPECT_EQ(ToOpenGlMinFilter(FilterMode::Linear, MipFilter::Nearest), static_cast<u32>(GL_LINEAR_MIPMAP_NEAREST));
	EXPECT_EQ(ToOpenGlMinFilter(FilterMode::Nearest, MipFilter::Linear), static_cast<u32>(GL_NEAREST_MIPMAP_LINEAR));
	EXPECT_EQ(ToOpenGlMinFilter(FilterMode::Linear, MipFilter::Linear), static_cast<u32>(GL_LINEAR_MIPMAP_LINEAR));
}

/**
 * @brief Test that the block formats map to the GL compressed internal formats: S3TC DXT5 for BC3, BPTC for BC7
 * @details glad, generated for the core profile, has no name for the S3TC values, so they are written as the extension
 *			defines them. Format and type stay 0: glCompressedTexImage2D takes neither
 */
TEST_F(OpenGlTypesTest, ToOpenGl_MapsBlockFormatsToTheCompressedInternalFormats) {
	EXPECT_EQ(ToOpenGl(PixelFormat::BC3RGBAUnorm).internalFormat, 0x83F3); // GL_COMPRESSED_RGBA_S3TC_DXT5_EXT
	EXPECT_EQ(ToOpenGl(PixelFormat::BC3RGBAUnormSrgb).internalFormat, 0x8C4F); // GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT
	EXPECT_EQ(ToOpenGl(PixelFormat::BC7RGBAUnorm).internalFormat, GL_COMPRESSED_RGBA_BPTC_UNORM);
	EXPECT_EQ(ToOpenGl(PixelFormat::BC7RGBAUnormSrgb).internalFormat, GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM);

	for (const auto format: {PixelFormat::BC3RGBAUnorm, PixelFormat::BC7RGBAUnormSrgb}) {
		EXPECT_EQ(ToOpenGl(format).format, 0u);
		EXPECT_EQ(ToOpenGl(format).type, 0u);
	}
}

/**
 * @brief Test that ASTC 4x4 maps to the values of KHR_texture_compression_astc_ldr, which no desktop core profile has
 * @details Only a driver that lists the extension samples it (OpenGlGraphicDevice::SupportsTextureFormat); the name
 *			is still known, so a texture of the format is refused by the driver and not by a missing case
 */
TEST_F(OpenGlTypesTest, ToOpenGl_MapsAstcToTheKhrInternalFormats) {
	EXPECT_EQ(ToOpenGl(PixelFormat::ASTC4x4RGBAUnorm).internalFormat, 0x93B0); // GL_COMPRESSED_RGBA_ASTC_4x4_KHR
	EXPECT_EQ(ToOpenGl(PixelFormat::ASTC4x4RGBAUnormSrgb).internalFormat, 0x93D0); // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_4x4_KHR
	EXPECT_EQ(ToOpenGl(PixelFormat::ASTC4x4RGBAUnorm).format, 0u);
	EXPECT_EQ(ToOpenGl(PixelFormat::ASTC4x4RGBAUnormSrgb).type, 0u);
}
