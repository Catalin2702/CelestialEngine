//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Upload/Platforms/Common/OpenGl
// File: OpenGlUploadQueueTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include <CelestialEngine/RHI/Texture/I_Texture.hpp>
#include <CelestialEngine/RHI/Upload/Platforms/Common/OpenGl/OpenGlUploadQueue.hpp>
#include <CelestialEngine/Tools/Tools.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <limits>
#include <stdexcept>

using CE::RHI::OpenGlUploadQueue;
using CE::RHI::TextureDescriptor;
using CE::RHI::TextureFileLevel;
using CE::RHI::TextureFileSource;
using CE::RHI::UploadTicket;

namespace {

/**
 * @brief Test fixture for the CPU fallback
 * @details No GL context exists here, so only what the queue answers without one is checked: its tickets, its Submit
 *			and the refusal that comes before any GL call. The upload itself is OpenGlTexture's constructor
 */
class OpenGlUploadQueueTest: public ::testing::Test {
protected:
	/**
	 * @brief Brings the loggers up: the refusal below is logged before it is thrown
	 */
	void SetUp() override { CE::Tools::Log::Init(); }
};

}

/**
 * @brief Test that every ticket is complete, from the first to the last a timeline could reach
 * @details The copy happens inside glTexImage2D, and the driver orders it before every later draw on the context: there
 *			is nothing left to wait for by the time a ticket exists
 */
TEST_F(OpenGlUploadQueueTest, IsComplete_IsTrueForEveryTicket) {
	const OpenGlUploadQueue queue;

	EXPECT_TRUE(queue.IsComplete(UploadTicket{}));
	EXPECT_TRUE(queue.IsComplete(UploadTicket{1}));
	EXPECT_TRUE(queue.IsComplete(UploadTicket{std::numeric_limits<u64>::max()}));
}

/**
 * @brief Test that Submit changes nothing: there is no batch to send
 */
TEST_F(OpenGlUploadQueueTest, Submit_IsANoOp) {
	OpenGlUploadQueue queue;

	queue.Submit();
	queue.Submit();

	EXPECT_TRUE(queue.IsComplete(UploadTicket{1}));
}

/**
 * @brief Test that an upload without initial data is refused before it reaches GL
 * @details The same refusal on every backend: an upload of nothing is a CreateTexture with a misleading name
 */
TEST_F(OpenGlUploadQueueTest, UploadTexture_WithoutInitialData_Throws) {
	OpenGlUploadQueue queue;

	TextureDescriptor descriptor{};
	descriptor.width = 4;
	descriptor.height = 4;

	EXPECT_THROW(static_cast<void>(queue.UploadTexture(descriptor)), std::runtime_error);
}

/**
 * @brief Test that a baked chain whose data holds level 0 alone is refused before it reaches GL
 * @details The texture's own check, run before glGenTextures: a size that does not match the levels the descriptor
 *			says it brings must never reach glTexImage2D, which would read past the end of the span
 */
TEST_F(OpenGlUploadQueueTest, UploadTexture_BakedChainOfTheWrongSize_Throws) {
	OpenGlUploadQueue queue;
	constexpr std::array<std::byte, 64> levelZero{}; // 4x4 RGBA8: level 0 alone

	TextureDescriptor descriptor{};
	descriptor.width = 4;
	descriptor.height = 4;
	descriptor.mipLevelCount = 3;
	descriptor.mipSource = CE::RHI::MipSource::InitialData;
	descriptor.initialData = levelZero;

	EXPECT_THROW(static_cast<void>(queue.UploadTexture(descriptor)), std::runtime_error);
}

/**
 * @brief Test that the queue says it belongs to OpenGL
 */
TEST_F(OpenGlUploadQueueTest, GetGraphicApi_IsOpenGl) {
	const OpenGlUploadQueue queue;

	EXPECT_EQ(queue.GetGraphicApi(), CE::Types::GraphicsApi::OpenGL);
}

/**
 * @brief Test that the CPU fallback says it loads no file, and refuses one before any GL call
 * @details OpenGL has no way for the GPU to read a file: a caller asks SupportsFileUploads and reads the file itself
 */
TEST_F(OpenGlUploadQueueTest, UploadTextureFromFile_IsRefused) {
	OpenGlUploadQueue queue;
	EXPECT_FALSE(queue.SupportsFileUploads());

	TextureDescriptor descriptor{};
	descriptor.width = 4;
	descriptor.height = 4;
	descriptor.mipSource = CE::RHI::MipSource::InitialData;
	descriptor.format = CE::Types::PixelFormat::BC7RGBAUnorm;
	descriptor.usage = CE::Types::TextureUsage::ShaderRead;
	constexpr std::array levels{TextureFileLevel{.offset = 0, .size = 16}};

	EXPECT_THROW(static_cast<void>(queue.UploadTextureFromFile(descriptor, TextureFileSource{.virtualPath = "test://a.ktx2", .levels = levels})), std::runtime_error);
}
