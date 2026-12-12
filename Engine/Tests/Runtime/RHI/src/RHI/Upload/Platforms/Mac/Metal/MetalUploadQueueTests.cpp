//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Upload/Platforms/Mac/Metal
// File: MetalUploadQueueTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include <CelestialEngine/IO/FileSystem/FileSystem.hpp>
#include <CelestialEngine/RHI/Conversion/Platforms/Mac/Metal/MetalConversion.hpp>
#include <CelestialEngine/RHI/Texture/Platforms/Mac/Metal/MetalTexture.hpp>
#include <CelestialEngine/RHI/Upload/Platforms/Mac/Metal/MetalUploadQueue.hpp>
#include <CelestialEngine/Tools/Tools.hpp>

#include <Metal/Metal.hpp>

#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace CE;
using RHI::MetalTexture;
using RHI::MetalUploadQueue;
using RHI::TextureDescriptor;
using RHI::TextureFileLevel;
using RHI::TextureFileSource;
using RHI::TextureUpload;
using RHI::UploadTicket;
using Types::PixelFormat;

namespace {

/// Long enough for a loaded machine, short enough that a GPU that never signals fails the test instead of the job
constexpr auto Timeout = std::chrono::seconds(5);

/**
 * @brief A size x size RGBA8 image whose texel i holds the bytes i, i + 1, i + 2, 255
 * @details Different in every texel and in every channel, so a copy that swaps rows, channels or offsets shows up
 */
std::vector<std::byte> MakeTexels(const u32 size) {
	std::vector<std::byte> texels(static_cast<std::size_t>(size) * size * 4);
	for (std::size_t i = 0; i < static_cast<std::size_t>(size) * size; ++i) {
		texels[(i * 4) + 0] = static_cast<std::byte>(i);
		texels[(i * 4) + 1] = static_cast<std::byte>(i + 1);
		texels[(i * 4) + 2] = static_cast<std::byte>(i + 2);
		texels[(i * 4) + 3] = std::byte{255};
	}
	return texels;
}

/**
 * @brief An RGBA8, shader-read descriptor of the given texels
 * @details Filled field by field rather than with designated initializers, which would have to name debugName too
 *			(-Wmissing-designated-field-initializers)
 */
TextureDescriptor MakeDescriptor(const u32 width, const u32 height, const std::span<const std::byte> texels, const u32 mipLevelCount = 1) {
	TextureDescriptor descriptor{};
	descriptor.width = width;
	descriptor.height = height;
	descriptor.mipLevelCount = mipLevelCount;
	descriptor.format = PixelFormat::RGBA8Unorm;
	descriptor.usage = Types::TextureUsage::ShaderRead;
	descriptor.initialData = texels;
	return descriptor;
}

/**
 * @brief The whole chain of a 4x4 RGBA8 texture, level 0 first: MakeTexels(4), then a 2x2 and a 1x1 of values no box
 *		  filter of level 0 could produce
 * @details A level the GPU had computed instead of copied would hold averages of level 0, never these bytes
 */
std::vector<std::byte> MakeBakedChain() {
	auto chain = MakeTexels(4);
	for (int i = 0; i < 2 * 2 * 4; ++i)
		chain.push_back(static_cast<std::byte>(200 + i));
	for (const int value : {7, 77, 177, 250})
		chain.push_back(static_cast<std::byte>(value));
	return chain;
}

/**
 * @brief The descriptor of MakeBakedChain: 4x4, three levels, all of them in the data
 */
TextureDescriptor MakeBakedDescriptor(const std::span<const std::byte> chain) {
	auto descriptor = MakeDescriptor(4, 4, chain, 3);
	descriptor.mipSource = RHI::MipSource::InitialData;
	return descriptor;
}

/**
 * @brief count bytes, byte i holding (i * 7 + 3) mod 256: BC7 blocks no encoder wrote, which the copy must keep as they are
 * @details A copy moves blocks without decoding them, so any 16 bytes are a block it can be checked with. Different
 *			everywhere, so a row of blocks read from the wrong offset shows up
 */
std::vector<std::byte> MakeBlocks(const std::size_t count) {
	std::vector<std::byte> blocks(count);
	for (std::size_t i = 0; i < count; ++i)
		blocks[i] = static_cast<std::byte>((i * 7) + 3);
	return blocks;
}

/**
 * @brief A BC7 sRGB, shader-read descriptor of the given blocks, every level in them
 */
TextureDescriptor MakeBc7Descriptor(const u32 width, const u32 height, const std::span<const std::byte> blocks, const u32 mipLevelCount) {
	auto descriptor = MakeDescriptor(width, height, blocks, mipLevelCount);
	descriptor.format = PixelFormat::BC7RGBAUnormSrgb;
	descriptor.mipSource = RHI::MipSource::InitialData;
	return descriptor;
}

/**
 * @brief An ASTC 4x4 sRGB, shader-read descriptor whose levels come from a file: no initial data of its own
 */
TextureDescriptor MakeAstcFileDescriptor(const u32 width, const u32 height, const u32 mipLevelCount) {
	TextureDescriptor descriptor{};
	descriptor.width = width;
	descriptor.height = height;
	descriptor.mipLevelCount = mipLevelCount;
	descriptor.mipSource = RHI::MipSource::InitialData;
	descriptor.format = PixelFormat::ASTC4x4RGBAUnormSrgb;
	descriptor.usage = Types::TextureUsage::ShaderRead;
	return descriptor;
}

/**
 * @brief Test fixture for the Metal upload queue, on the machine's real GPU
 * @details Skipped where Metal has no device - a virtual machine, a CI runner without a GPU. Everything else is the
 *			real path: a private texture, a staging buffer, a blit on the queue's own command queue, a shared event
 */
class MetalUploadQueueTest: public ::testing::Test {
protected:
	/**
	 * @brief Brings the loggers up and the system's default device, or skips the test without one
	 */
	void SetUp() override {
		Tools::Log::Init();

		device = NS::TransferPtr(MTL::CreateSystemDefaultDevice());
		if (not device)
			GTEST_SKIP() << "No Metal device on this machine";

		queue = std::make_unique<MetalUploadQueue>(device.get());

		// The file uploads read through IO::FileSystem, like every engine file: a temporary folder of this test's own
		const auto* const test = ::testing::UnitTest::GetInstance()->current_test_info();
		directory = std::filesystem::temp_directory_path() / std::format("CE_MetalUploadQueueTests_{}", test->name());
		std::filesystem::remove_all(directory);
		std::filesystem::create_directories(directory);
		ASSERT_TRUE(IO::FileSystem::Mount("metaltest", directory, IO::MountAccess::ReadOnly).has_value());
	}

	/**
	 * @brief Destroys the queue before the device it borrows, and removes the test's folder
	 */
	void TearDown() override {
		queue.reset();
		IO::FileSystem::Unmount("metaltest");
		std::filesystem::remove_all(directory);
	}

	/**
	 * @brief Writes a file into the test's folder, which metaltest:// reaches
	 * @param name The file's name
	 * @param bytes Its content
	 */
	void WriteFile(const std::string& name, const std::span<const std::byte> bytes) const {
		std::ofstream stream(directory / name, std::ios::binary);
		stream.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	}

	/**
	 * @brief Polls the queue until the ticket is complete or the timeout runs out
	 * @param ticket The ticket to wait for
	 * @return bool True when the ticket completed in time
	 * @details Polling is exactly what the engine does - IsComplete once a frame - only faster
	 */
	[[nodiscard]] bool WaitFor(const UploadTicket ticket) const {
		const auto deadline = std::chrono::steady_clock::now() + Timeout;
		while (not queue->IsComplete(ticket)) {
			if (std::chrono::steady_clock::now() > deadline)
				return false;
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		return true;
	}

	/**
	 * @brief Copies one level of a texture into a shared buffer and returns its bytes
	 * @param texture The texture, in any format: the level is measured in its format's blocks
	 * @param level The mip level to read
	 * @return std::vector<std::byte> The level's rows of blocks, top to bottom, tightly packed - texels for a plain format
	 * @details A private texture cannot be read by the CPU at all: the GPU has to copy it out first, on a queue of
	 *			this test's own, waited on. It is the upload run backwards
	 */
	[[nodiscard]] std::vector<std::byte> ReadBack(const RHI::I_Texture& texture, const u32 level) const {
		const auto autoreleasePool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());

		MTL::Texture* const nativeTexture = static_cast<const MetalTexture&>(texture).GetTexture();
		const auto format = RHI::FromMetal(nativeTexture->pixelFormat());
		const auto width = static_cast<u32>(std::max<NS::UInteger>(1, nativeTexture->width() >> level));
		const auto height = static_cast<u32>(std::max<NS::UInteger>(1, nativeTexture->height() >> level));
		const auto bytesPerRow = static_cast<NS::UInteger>(RHI::GetRowByteSize(width, format));
		const auto bytesPerImage = static_cast<NS::UInteger>(RHI::GetImageByteSize(width, height, format));

		const auto readBuffer = NS::TransferPtr(device->newBuffer(bytesPerImage, MTL::ResourceStorageModeShared));
		const auto readQueue = NS::TransferPtr(device->newCommandQueue());

		MTL::CommandBuffer* const commandBuffer = readQueue->commandBuffer();
		MTL::BlitCommandEncoder* const blitEncoder = commandBuffer->blitCommandEncoder();
		blitEncoder->copyFromTexture(nativeTexture, 0, level, MTL::Origin::Make(0, 0, 0), MTL::Size::Make(width, height, 1),
			readBuffer.get(), 0, bytesPerRow, bytesPerImage);
		blitEncoder->endEncoding();
		commandBuffer->commit();
		commandBuffer->waitUntilCompleted();

		std::vector<std::byte> bytes(bytesPerImage);
		std::memcpy(bytes.data(), readBuffer->contents(), bytes.size());
		return bytes;
	}

protected:
	NS::SharedPtr<MTL::Device> device;
	std::filesystem::path directory;
	/// A pointer rather than a member, so SetUp can skip before building it and the destructor test can end it early
	std::unique_ptr<MetalUploadQueue> queue;
};

}

// ============================================================================
// Tickets
// ============================================================================

/**
 * @brief Test that a ticket is not complete until its batch is submitted, and is once the GPU has run it
 * @details The batch only leaves at Submit: before that no GPU has seen it, and nothing can have signalled its value
 */
TEST_F(MetalUploadQueueTest, Ticket_CompletesOnlyAfterSubmit) {
	const auto texels = MakeTexels(4);
	const TextureUpload upload = queue->UploadTexture(MakeDescriptor(4, 4, texels));

	ASSERT_NE(upload.texture, nullptr);
	EXPECT_GT(upload.ticket, UploadTicket{});
	EXPECT_FALSE(queue->IsComplete(upload.ticket));

	queue->Submit();

	EXPECT_TRUE(WaitFor(upload.ticket));
}

/**
 * @brief Test that the default ticket is complete on a queue that has done nothing yet
 */
TEST_F(MetalUploadQueueTest, DefaultTicket_IsAlwaysComplete) {
	EXPECT_TRUE(queue->IsComplete(UploadTicket{}));
}

/**
 * @brief Test that every upload of one batch shares its ticket, and the next batch gets a later one
 * @details One signal per batch, not per upload: the ticket is the batch's value on the timeline
 */
TEST_F(MetalUploadQueueTest, Tickets_AreOnePerBatchAndGrow) {
	const auto texels = MakeTexels(2);

	const auto first = queue->UploadTexture(MakeDescriptor(2, 2, texels));
	const auto second = queue->UploadTexture(MakeDescriptor(2, 2, texels));
	EXPECT_EQ(first.ticket, second.ticket);

	queue->Submit();

	const auto third = queue->UploadTexture(MakeDescriptor(2, 2, texels));
	EXPECT_GT(third.ticket, second.ticket);

	queue->Submit();
	EXPECT_TRUE(WaitFor(third.ticket));

	// A queue runs its batches in order, so the later ticket being reached means the earlier one was too
	EXPECT_TRUE(queue->IsComplete(first.ticket));
}

/**
 * @brief Test that a Submit with nothing recorded sends nothing and does not move the timeline
 */
TEST_F(MetalUploadQueueTest, Submit_WithNothingRecorded_KeepsTheNextTicket) {
	const auto texels = MakeTexels(2);

	const auto first = queue->UploadTexture(MakeDescriptor(2, 2, texels));
	queue->Submit();
	queue->Submit();
	queue->Submit();

	const auto second = queue->UploadTexture(MakeDescriptor(2, 2, texels));
	EXPECT_EQ(second.ticket.value, first.ticket.value + 1);

	queue->Submit();
	EXPECT_TRUE(WaitFor(second.ticket));
}

// ============================================================================
// Contents
// ============================================================================

/**
 * @brief Test that the texture holds exactly the texels it was uploaded with
 */
TEST_F(MetalUploadQueueTest, UploadTexture_CopiesTheTexels) {
	const auto texels = MakeTexels(4);
	const auto upload = queue->UploadTexture(MakeDescriptor(4, 4, texels));
	queue->Submit();
	ASSERT_TRUE(WaitFor(upload.ticket));

	EXPECT_EQ(ReadBack(*upload.texture, 0), texels);
}

/**
 * @brief Test that a non-square texture keeps its rows in order
 * @details A copy that took the height for the width, or the wrong bytes per row, would shear or wrap the rows
 */
TEST_F(MetalUploadQueueTest, UploadTexture_NonSquare_KeepsTheRows) {
	std::vector<std::byte> texels(static_cast<std::size_t>(8) * 2 * 4);
	for (std::size_t i = 0; i < texels.size(); ++i)
		texels[i] = static_cast<std::byte>(i);

	const auto upload = queue->UploadTexture(MakeDescriptor(8, 2, texels));
	queue->Submit();
	ASSERT_TRUE(WaitFor(upload.ticket));

	EXPECT_EQ(ReadBack(*upload.texture, 0), texels);
}

/**
 * @brief Test that the caller's texels can be overwritten as soon as UploadTexture returns
 * @details The staging buffer is a copy, made inside the call: the span is borrowed for the call only
 */
TEST_F(MetalUploadQueueTest, UploadTexture_DoesNotReadTheSpanAfterReturning) {
	auto texels = MakeTexels(4);
	const auto expected = texels;

	const auto upload = queue->UploadTexture(MakeDescriptor(4, 4, texels));
	std::ranges::fill(texels, std::byte{0});

	queue->Submit();
	ASSERT_TRUE(WaitFor(upload.ticket));

	EXPECT_EQ(ReadBack(*upload.texture, 0), expected);
}

/**
 * @brief Test that the mip chain is computed on the GPU, after the copy, from the uploaded level
 * @details A 2x2 of black and white texels averages to grey in the 1x1 level. Black would mean the mips were computed
 *			before the copy had landed
 */
TEST_F(MetalUploadQueueTest, UploadTexture_WithMips_BuildsTheChainFromTheTexels) {
	constexpr std::array<std::byte, 16> texels{ // 2x2 RGBA8
		std::byte{0}, std::byte{0}, std::byte{0}, std::byte{255},    std::byte{255}, std::byte{255}, std::byte{255}, std::byte{255},
		std::byte{255}, std::byte{255}, std::byte{255}, std::byte{255}, std::byte{0}, std::byte{0}, std::byte{0}, std::byte{255},
	};

	const auto upload = queue->UploadTexture(MakeDescriptor(2, 2, texels, 2));
	queue->Submit();
	ASSERT_TRUE(WaitFor(upload.ticket));

	ASSERT_EQ(upload.texture->GetMipLevelCount(), 2u);
	const auto level1 = ReadBack(*upload.texture, 1);
	ASSERT_EQ(level1.size(), 4u);

	for (std::size_t channel = 0; channel < 3; ++channel) {
		const auto value = std::to_integer<int>(level1[channel]);
		EXPECT_GE(value, 120) << "channel " << channel;
		EXPECT_LE(value, 135) << "channel " << channel;
	}
	EXPECT_EQ(std::to_integer<int>(level1[3]), 255);
}

/**
 * @brief Test that a baked chain lands level by level, each where it belongs and as it was given
 * @details The offsets are the point: level 1 starts 64 bytes into the staging buffer, level 2 at 80. A wrong offset, a
 *			wrong row size or a generateMipmaps left running would each change at least one of these bytes
 */
TEST_F(MetalUploadQueueTest, UploadTexture_BakedChain_KeepsEveryLevel) {
	const auto chain = MakeBakedChain();

	const auto upload = queue->UploadTexture(MakeBakedDescriptor(chain));
	queue->Submit();
	ASSERT_TRUE(WaitFor(upload.ticket));

	const std::span<const std::byte> expected{chain};
	EXPECT_EQ(ReadBack(*upload.texture, 0), std::vector(expected.begin(), expected.begin() + 64));
	EXPECT_EQ(ReadBack(*upload.texture, 1), std::vector(expected.begin() + 64, expected.begin() + 80));
	EXPECT_EQ(ReadBack(*upload.texture, 2), std::vector(expected.begin() + 80, expected.end()));
}

/**
 * @brief Test that a baked chain whose data holds level 0 alone is refused
 */
TEST_F(MetalUploadQueueTest, UploadTexture_BakedChainOfTheWrongSize_Throws) {
	const auto texels = MakeTexels(4);

	EXPECT_THROW(static_cast<void>(queue->UploadTexture(MakeBakedDescriptor(texels))), std::runtime_error);
}

/**
 * @brief Test that MetalTexture's own path - CreateTexture, no upload queue - writes a baked chain level by level too
 * @details It needs no command queue for that: nothing is generated. The read back runs on a queue of the fixture's
 */
TEST_F(MetalUploadQueueTest, MetalTexture_BakedChain_KeepsEveryLevelWithoutACommandQueue) {
	const auto chain = MakeBakedChain();
	const MetalTexture texture(device.get(), nullptr, MakeBakedDescriptor(chain));

	const std::span<const std::byte> expected{chain};
	EXPECT_EQ(ReadBack(texture, 0), std::vector(expected.begin(), expected.begin() + 64));
	EXPECT_EQ(ReadBack(texture, 1), std::vector(expected.begin() + 64, expected.begin() + 80));
	EXPECT_EQ(ReadBack(texture, 2), std::vector(expected.begin() + 80, expected.end()));
}

/**
 * @brief Test that MetalTexture keeps a texture the CPU writes in shared memory, never managed
 * @details Apple Silicon has one memory for CPU and GPU: replaceRegion writes the bytes the GPU samples, with no copy
 *			to keep in step, which is all managed would add
 */
TEST_F(MetalUploadQueueTest, MetalTexture_WithInitialData_IsShared) {
	const auto texels = MakeTexels(4);
	const MetalTexture texture(device.get(), nullptr, MakeDescriptor(4, 4, texels));

	EXPECT_EQ(texture.GetTexture()->storageMode(), MTL::StorageModeShared);
	EXPECT_EQ(ReadBack(texture, 0), texels);
}

/**
 * @brief Test that MetalTexture keeps a texture nothing uploads to in private memory, the GPU's own layout
 */
TEST_F(MetalUploadQueueTest, MetalTexture_WithoutInitialData_IsPrivate) {
	auto descriptor = MakeDescriptor(4, 4, {});
	descriptor.usage = Types::TextureUsage::RenderTarget | Types::TextureUsage::ShaderRead;
	const MetalTexture texture(device.get(), nullptr, descriptor);

	EXPECT_EQ(texture.GetTexture()->storageMode(), MTL::StorageModePrivate);
}

/**
 * @brief Test that the texture is private and answers with the descriptor's size, format, usage and levels
 * @details Private is the point of the upload: the GPU's own layout, which the CPU never maps
 */
TEST_F(MetalUploadQueueTest, UploadTexture_MakesAPrivateTextureOfTheDescriptor) {
	const auto texels = MakeTexels(4);
	const auto upload = queue->UploadTexture(MakeDescriptor(4, 4, texels, 3));

	const auto& texture = static_cast<const MetalTexture&>(*upload.texture);
	EXPECT_EQ(texture.GetTexture()->storageMode(), MTL::StorageModePrivate);
	EXPECT_EQ(texture.GetWidth(), 4u);
	EXPECT_EQ(texture.GetHeight(), 4u);
	EXPECT_EQ(texture.GetMipLevelCount(), 3u);
	EXPECT_EQ(texture.GetFormat(), PixelFormat::RGBA8Unorm);
	EXPECT_EQ(texture.GetUsage(), Types::TextureUsage::ShaderRead);
	EXPECT_EQ(texture.GetGraphicApi(), Types::GraphicsApi::Metal);

	queue->Submit();
	EXPECT_TRUE(WaitFor(upload.ticket));
}

// ============================================================================
// Refusals
// ============================================================================

/**
 * @brief Test that an upload without initial data is refused
 */
TEST_F(MetalUploadQueueTest, UploadTexture_WithoutInitialData_Throws) {
	EXPECT_THROW(static_cast<void>(queue->UploadTexture(MakeDescriptor(4, 4, {}))), std::runtime_error);
}

/**
 * @brief Test that texels that do not fill the texture exactly are refused
 */
TEST_F(MetalUploadQueueTest, UploadTexture_WrongDataSize_Throws) {
	const auto texels = MakeTexels(4);

	EXPECT_THROW(static_cast<void>(queue->UploadTexture(MakeDescriptor(8, 8, texels))), std::runtime_error);
}

/**
 * @brief Test that more levels than the texture can have are refused
 */
TEST_F(MetalUploadQueueTest, UploadTexture_TooManyMipLevels_Throws) {
	const auto texels = MakeTexels(4);

	EXPECT_THROW(static_cast<void>(queue->UploadTexture(MakeDescriptor(4, 4, texels, 4))), std::runtime_error);
}

/**
 * @brief Test that a refused upload opens no batch: the next one still gets the first ticket
 */
TEST_F(MetalUploadQueueTest, UploadTexture_Refused_RecordsNothing) {
	EXPECT_THROW(static_cast<void>(queue->UploadTexture(MakeDescriptor(4, 4, {}))), std::runtime_error);

	const auto texels = MakeTexels(2);
	const auto upload = queue->UploadTexture(MakeDescriptor(2, 2, texels));
	EXPECT_EQ(upload.ticket, UploadTicket{1});

	queue->Submit();
	EXPECT_TRUE(WaitFor(upload.ticket));
}

// ============================================================================
// Lifetime
// ============================================================================

/**
 * @brief Test that destroying the queue sends the open batch and waits for it: the texture is filled anyway
 * @details A texture somebody still holds must not be left half made because its queue went first. The texture outlives
 *			the queue (it is shared), and holds the texels
 */
TEST_F(MetalUploadQueueTest, Destructor_SubmitsAndWaitsForTheOpenBatch) {
	const auto texels = MakeTexels(4);
	const auto upload = queue->UploadTexture(MakeDescriptor(4, 4, texels));

	queue.reset();

	EXPECT_EQ(ReadBack(*upload.texture, 0), texels);
}

// ============================================================================
// Block-Compressed Textures
// ============================================================================

/**
 * @brief Test that the block formats name Metal's BC formats, and come back from them
 */
TEST_F(MetalUploadQueueTest, ToMetal_MapsTheBlockFormatsBothWays) {
	EXPECT_EQ(RHI::ToMetal(PixelFormat::BC3RGBAUnorm), MTL::PixelFormatBC3_RGBA);
	EXPECT_EQ(RHI::ToMetal(PixelFormat::BC3RGBAUnormSrgb), MTL::PixelFormatBC3_RGBA_sRGB);
	EXPECT_EQ(RHI::ToMetal(PixelFormat::BC7RGBAUnorm), MTL::PixelFormatBC7_RGBAUnorm);
	EXPECT_EQ(RHI::ToMetal(PixelFormat::BC7RGBAUnormSrgb), MTL::PixelFormatBC7_RGBAUnorm_sRGB);

	for (const auto format: {PixelFormat::BC3RGBAUnorm, PixelFormat::BC3RGBAUnormSrgb, PixelFormat::BC7RGBAUnorm, PixelFormat::BC7RGBAUnormSrgb})
		EXPECT_EQ(RHI::FromMetal(RHI::ToMetal(format)), format) << std::format("{}", format);
}

/**
 * @brief Test that a BC7 image that does not fill its blocks is copied whole: 5x3 is 2x1 blocks, 32 bytes
 * @details The staging buffer's rows are rows of blocks (32 bytes here, for 5 texels), while the copy's size is the
 *			level's own 5x3: counted in texels, the row would be 20 bytes and the second block would be cut in half
 */
TEST_F(MetalUploadQueueTest, UploadTexture_Bc7_CopiesPartialBlocksWhole) {
	const auto blocks = MakeBlocks(32);

	const auto upload = queue->UploadTexture(MakeBc7Descriptor(5, 3, blocks, 1));
	queue->Submit();
	ASSERT_TRUE(WaitFor(upload.ticket));

	EXPECT_EQ(upload.texture->GetFormat(), PixelFormat::BC7RGBAUnormSrgb);
	EXPECT_EQ(ReadBack(*upload.texture, 0), blocks);
}

/**
 * @brief Test that a BC7 chain keeps every level, each found where the levels above it end: 64 + 16 + 16 + 16 bytes
 * @details The levels below 4x4 are a block each: a chain measured in texels would put levels 2 and 3 at the wrong
 *			offsets, and read past the end of the data for the last one
 */
TEST_F(MetalUploadQueueTest, UploadTexture_Bc7Chain_KeepsEveryLevel) {
	const auto blocks = MakeBlocks(112);

	const auto upload = queue->UploadTexture(MakeBc7Descriptor(8, 8, blocks, 4));
	queue->Submit();
	ASSERT_TRUE(WaitFor(upload.ticket));

	const std::span<const std::byte> expected{blocks};
	EXPECT_EQ(ReadBack(*upload.texture, 0), std::vector(expected.begin(), expected.begin() + 64));
	EXPECT_EQ(ReadBack(*upload.texture, 1), std::vector(expected.begin() + 64, expected.begin() + 80));
	EXPECT_EQ(ReadBack(*upload.texture, 2), std::vector(expected.begin() + 80, expected.begin() + 96));
	EXPECT_EQ(ReadBack(*upload.texture, 3), std::vector(expected.begin() + 96, expected.end()));
}

/**
 * @brief Test that MetalTexture's own path - replaceRegion, no queue - writes a BC7 chain with the same block rows
 */
TEST_F(MetalUploadQueueTest, MetalTexture_Bc7Chain_KeepsEveryLevel) {
	const auto blocks = MakeBlocks(112);
	const MetalTexture texture(device.get(), nullptr, MakeBc7Descriptor(8, 8, blocks, 4));

	const std::span<const std::byte> expected{blocks};
	EXPECT_EQ(ReadBack(texture, 0), std::vector(expected.begin(), expected.begin() + 64));
	EXPECT_EQ(ReadBack(texture, 3), std::vector(expected.begin() + 96, expected.end()));
}

/**
 * @brief Test that a BC7 texture something could render into is refused before anything is allocated
 */
TEST_F(MetalUploadQueueTest, UploadTexture_Bc7RenderTarget_Throws) {
	const auto blocks = MakeBlocks(16);
	auto descriptor = MakeBc7Descriptor(4, 4, blocks, 1);
	descriptor.usage = Types::TextureUsage::RenderTarget | Types::TextureUsage::ShaderRead;

	EXPECT_THROW(static_cast<void>(queue->UploadTexture(descriptor)), std::runtime_error);
}

/**
 * @brief Test that a BC7 chain the GPU would have to compute is refused: generateMipmaps cannot encode blocks
 */
TEST_F(MetalUploadQueueTest, UploadTexture_Bc7GeneratedChain_Throws) {
	const auto blocks = MakeBlocks(16);
	auto descriptor = MakeBc7Descriptor(4, 4, blocks, 3);
	descriptor.mipSource = RHI::MipSource::Generate;

	EXPECT_THROW(static_cast<void>(queue->UploadTexture(descriptor)), std::runtime_error);
}

/**
 * @brief Test that the queue says it belongs to Metal
 */
TEST_F(MetalUploadQueueTest, GetGraphicApi_IsMetal) {
	EXPECT_EQ(queue->GetGraphicApi(), Types::GraphicsApi::Metal);
}

// ============================================================================
// ASTC and file uploads
// ============================================================================

/**
 * @brief Test that the ASTC 4x4 formats map to Metal's LDR ones and back
 */
TEST_F(MetalUploadQueueTest, ToMetal_MapsAstcBothWays) {
	EXPECT_EQ(RHI::ToMetal(PixelFormat::ASTC4x4RGBAUnorm), MTL::PixelFormatASTC_4x4_LDR);
	EXPECT_EQ(RHI::ToMetal(PixelFormat::ASTC4x4RGBAUnormSrgb), MTL::PixelFormatASTC_4x4_sRGB);
	EXPECT_EQ(RHI::FromMetal(MTL::PixelFormatASTC_4x4_LDR), PixelFormat::ASTC4x4RGBAUnorm);
	EXPECT_EQ(RHI::FromMetal(MTL::PixelFormatASTC_4x4_sRGB), PixelFormat::ASTC4x4RGBAUnormSrgb);
}

/**
 * @brief Test that the queue has file uploads: every Mac the engine runs on gives it an MTL::IOCommandQueue
 */
TEST_F(MetalUploadQueueTest, SupportsFileUploads_IsTrue) {
	EXPECT_TRUE(queue->SupportsFileUploads());
}

/**
 * @brief Test that every level is loaded from its own offset, whatever order the file keeps them in
 * @details The file holds 32 bytes of something else, then the levels smallest first, as KTX 2.0 stores them: a load
 *			that ignored the offsets, or took the levels in file order, would read back other bytes
 */
TEST_F(MetalUploadQueueTest, UploadTextureFromFile_LoadsEveryLevelFromItsOffset) {
	const auto chain = MakeBlocks(112); // 8x8: 64 + 16 + 16 + 16
	std::vector<std::byte> file(32, std::byte{0xEE});
	const std::vector<TextureFileLevel> levels{{.offset = 80, .size = 64}, {.offset = 64, .size = 16}, {.offset = 48, .size = 16}, {.offset = 32, .size = 16}};
	file.insert(file.end(), chain.begin() + 96, chain.end());
	file.insert(file.end(), chain.begin() + 80, chain.begin() + 96);
	file.insert(file.end(), chain.begin() + 64, chain.begin() + 80);
	file.insert(file.end(), chain.begin(), chain.begin() + 64);
	WriteFile("Chain.astc.ktx2", file);

	const auto upload = queue->UploadTextureFromFile(MakeAstcFileDescriptor(8, 8, 4), {.virtualPath = "metaltest://Chain.astc.ktx2", .levels = levels});
	ASSERT_TRUE(upload.has_value());
	EXPECT_FALSE(queue->IsComplete(upload->ticket));
	queue->Submit();
	ASSERT_TRUE(WaitFor(upload->ticket));

	EXPECT_EQ(upload->texture->GetFormat(), PixelFormat::ASTC4x4RGBAUnormSrgb);
	EXPECT_EQ(ReadBack(*upload->texture, 0), std::vector(chain.begin(), chain.begin() + 64));
	EXPECT_EQ(ReadBack(*upload->texture, 1), std::vector(chain.begin() + 64, chain.begin() + 80));
	EXPECT_EQ(ReadBack(*upload->texture, 2), std::vector(chain.begin() + 80, chain.begin() + 96));
	EXPECT_EQ(ReadBack(*upload->texture, 3), std::vector(chain.begin() + 96, chain.end()));
}

/**
 * @brief Test that a file upload and a staging upload made between two Submits share one ticket, complete together
 * @details The batch's command buffer waits for the I/O half before it signals the timeline: one value covers both
 */
TEST_F(MetalUploadQueueTest, UploadTextureFromFile_SharesTheBatchOfUploadTexture) {
	const auto blocks = MakeBlocks(16);
	WriteFile("Block.astc.ktx2", blocks);
	const std::array levels{TextureFileLevel{.offset = 0, .size = 16}};
	const auto texels = MakeTexels(4);

	const auto fromFile = queue->UploadTextureFromFile(MakeAstcFileDescriptor(4, 4, 1), {.virtualPath = "metaltest://Block.astc.ktx2", .levels = levels});
	ASSERT_TRUE(fromFile.has_value());
	const auto fromMemory = queue->UploadTexture(MakeDescriptor(4, 4, texels));
	EXPECT_EQ(fromFile->ticket, fromMemory.ticket);

	queue->Submit();
	ASSERT_TRUE(WaitFor(fromFile->ticket));
	EXPECT_EQ(ReadBack(*fromFile->texture, 0), blocks);
	EXPECT_EQ(ReadBack(*fromMemory.texture, 0), texels);
}

/**
 * @brief Test that a batch of file uploads alone - no staging upload at all - still completes its ticket
 * @details Submit opens a command buffer only to wait for the I/O event and signal the timeline: without it the
 *			ticket of a batch that only loads files would never be reached
 */
TEST_F(MetalUploadQueueTest, UploadTextureFromFile_AloneInItsBatch_Completes) {
	WriteFile("Alone.astc.ktx2", MakeBlocks(16));
	const std::array levels{TextureFileLevel{.offset = 0, .size = 16}};

	const auto upload = queue->UploadTextureFromFile(MakeAstcFileDescriptor(4, 4, 1), {.virtualPath = "metaltest://Alone.astc.ktx2", .levels = levels});
	ASSERT_TRUE(upload.has_value());
	queue->Submit();

	EXPECT_TRUE(WaitFor(upload->ticket));
}

/**
 * @brief Test that a file shorter than its levels gives nothing, before anything is recorded, and the queue goes on
 * @details Metal does not check it: a load past the end of a file completes as if nothing were wrong, the texture
 *			left with whatever its memory held. The queue compares the levels with the file's size instead
 */
TEST_F(MetalUploadQueueTest, UploadTextureFromFile_FileCutShort_IsNothing) {
	WriteFile("Short.astc.ktx2", MakeBlocks(40)); // the 8x8 chain needs 112 bytes from offset 0
	const std::vector<TextureFileLevel> levels{{.offset = 0, .size = 64}, {.offset = 64, .size = 16}, {.offset = 80, .size = 16}, {.offset = 96, .size = 16}};

	EXPECT_FALSE(queue->UploadTextureFromFile(MakeAstcFileDescriptor(8, 8, 4),
		{.virtualPath = "metaltest://Short.astc.ktx2", .levels = levels}).has_value());

	const auto texels = MakeTexels(4);
	const auto next = queue->UploadTexture(MakeDescriptor(4, 4, texels));
	queue->Submit();
	EXPECT_TRUE(WaitFor(next.ticket));
}

/**
 * @brief Test that levels that do not fit the descriptor are refused before anything is opened or recorded
 */
TEST_F(MetalUploadQueueTest, UploadTextureFromFile_InvalidSource_Throws) {
	WriteFile("Block.astc.ktx2", MakeBlocks(16));
	const std::array wrongSize{TextureFileLevel{.offset = 0, .size = 8}};

	EXPECT_THROW(static_cast<void>(queue->UploadTextureFromFile(MakeAstcFileDescriptor(4, 4, 1),
		{.virtualPath = "metaltest://Block.astc.ktx2", .levels = wrongSize})), std::runtime_error);
}

/**
 * @brief Test that a file that does not exist is an answer, not an exception: the caller falls back to another
 */
TEST_F(MetalUploadQueueTest, UploadTextureFromFile_MissingFile_IsNothing) {
	const std::array levels{TextureFileLevel{.offset = 0, .size = 16}};

	EXPECT_FALSE(queue->UploadTextureFromFile(MakeAstcFileDescriptor(4, 4, 1),
		{.virtualPath = "metaltest://Missing.astc.ktx2", .levels = levels}).has_value());
}

/**
 * @brief Test that the destructor waits for an open batch of file loads too: the texture is whole afterwards
 */
TEST_F(MetalUploadQueueTest, Destructor_WaitsForTheFileLoads) {
	const auto blocks = MakeBlocks(16);
	WriteFile("Block.astc.ktx2", blocks);
	const std::array levels{TextureFileLevel{.offset = 0, .size = 16}};

	const auto upload = queue->UploadTextureFromFile(MakeAstcFileDescriptor(4, 4, 1), {.virtualPath = "metaltest://Block.astc.ktx2", .levels = levels});
	ASSERT_TRUE(upload.has_value());
	queue.reset();

	EXPECT_EQ(ReadBack(*upload->texture, 0), blocks);
}

/**
 * @brief Test that file loads still complete after more upload queues than Metal has working I/O queues to give
 * @details Once about fifteen MTL::IOCommandQueues have loaded something, the next ones accept commands and never run
 *			them. Every upload queue shares the process's one, so twenty of them, one after the other, all finish
 */
TEST_F(MetalUploadQueueTest, UploadTextureFromFile_ManyQueues_AllComplete) {
	const auto blocks{MakeBlocks(16)};
	WriteFile("Block.astc.ktx2", blocks);
	const std::array levels{TextureFileLevel{.offset = 0, .size = 16}};

	for (u32 i{0}; i < 20; ++i) {
		queue = std::make_unique<MetalUploadQueue>(device.get());
		const auto upload{queue->UploadTextureFromFile(MakeAstcFileDescriptor(4, 4, 1), {.virtualPath = "metaltest://Block.astc.ktx2", .levels = levels})};
		ASSERT_TRUE(upload.has_value());
		queue->Submit();
		ASSERT_TRUE(WaitFor(upload->ticket)) << "queue " << i;
		EXPECT_EQ(ReadBack(*upload->texture, 0), blocks) << "queue " << i;
	}
}
