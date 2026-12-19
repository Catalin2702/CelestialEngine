//
// Module: CelestialEngine/Engine/Tests/Runtime/Core/Render/Texture
// File: BakedTextureTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-19
//

#include <CelestialEngine/Core/Render/Texture/BakedTexture.hpp>
#include <CelestialEngine/RHI/RHI.hpp>
#include <CelestialEngine/RHI/Pipeline/NullPipelineCache.hpp>
#include <CelestialEngine/Tools/Tools.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace CE;
using Core::BakedTexture;
using Core::BakedTextureLayout;
using Types::PixelFormat;

namespace {

/// The files CMakeLists.txt bakes from data/BakedTexture/Gradient.png: 8x8, so 4 levels (8x8, 4x4, 2x2, 1x1). Texel
/// (x, y) is (16 + 32x, 64 + 16x, 240 - 32x), alpha 255 in the top half and 128 in the bottom one: the color moves
/// along a line, as in most real images, which is what a block's two endpoints can follow
constexpr auto UastcSrgb = "UastcSrgb.ktx2";
constexpr auto UastcLinear = "UastcLinear.ktx2";
constexpr auto RawSrgb = "RawSrgb.ktx2";
constexpr auto RawLinear = "RawLinear.ktx2";
/// The GPU-ready copies, transcoded by the tool from the same UASTC: no supercompression, the GPU's own format
constexpr auto AstcSrgb = "AstcSrgb.ktx2";
constexpr auto AstcLinear = "AstcLinear.ktx2";
constexpr auto Bc7Srgb = "Bc7Srgb.ktx2";

/// The chain of the 8x8 image: RGBA8 256 + 64 + 16 + 4 bytes; BC 64 + 16 + 16 + 16, the small levels a block each
constexpr std::size_t Rgba8ChainSize = 340;
constexpr std::size_t BlockChainSize = 112;

/**
 * @brief Reads one of the baked files whole
 * @param name The file's name in the folder CMakeLists.txt bakes into
 * @return std::vector<std::byte> The bytes, empty when the file is missing - which the test then reports
 */
std::vector<std::byte> ReadBaked(const std::string& name) {
	std::ifstream file(std::filesystem::path(CE_TEST_BAKED_TEXTURE_DIR) / name, std::ios::binary);
	const std::vector<char> chars{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};

	std::vector<std::byte> bytes(chars.size());
	std::ranges::transform(chars, bytes.begin(), [](const char c) { return static_cast<std::byte>(c); });
	return bytes;
}

/**
 * @class FakeUploadQueue
 * @brief A queue that only answers SupportsFileUploads, as it was told to
 */
class FakeUploadQueue final: public RHI::I_UploadQueue {
public:
	/**
	 * @brief A queue that loads files or not
	 */
	explicit FakeUploadQueue(const bool fileUploads): _fileUploads(fileUploads) {}

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] RHI::TextureUpload UploadTexture(const RHI::TextureDescriptor&) override { throw std::logic_error("unused"); }

	/**
	 * @brief What the constructor was given
	 */
	[[nodiscard]] bool SupportsFileUploads() const override { return _fileUploads; }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] std::optional<RHI::TextureUpload> UploadTextureFromFile(const RHI::TextureDescriptor&, const RHI::TextureFileSource&) override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	void Submit() override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] bool IsComplete(RHI::UploadTicket) const override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { throw std::logic_error("unused"); }

private:
	bool _fileUploads;
};

/**
 * @class FakeGraphicDevice
 * @brief A device that answers SupportsTextureFormat from a list, and creates nothing
 * @details ChooseTranscodeFormat and ChooseGpuReadyFormat only ask questions: every other method is outside these
 *			tests and throws if reached
 */
class FakeGraphicDevice final: public RHI::I_GraphicDevice {
public:
	/**
	 * @brief A device that samples exactly the given formats, and whose queue loads files when fileUploads is true
	 */
	explicit FakeGraphicDevice(std::vector<PixelFormat> supported, const bool fileUploads = true): _supported(std::move(supported)), _uploadQueue(fileUploads) {}

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] std::shared_ptr<RHI::I_ShaderModule> CreateShaderModule(const RHI::ShaderModuleDescriptor&) override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] std::shared_ptr<RHI::I_PipelineState> CreatePipelineState(const RHI::PipelineDescriptor&) override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] std::shared_ptr<RHI::I_IndexBuffer> CreateIndexBuffer(std::span<const u32>) override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] std::shared_ptr<RHI::I_VertexBuffer> CreateVertexBuffer(std::span<const f32>, const RHI::BufferLayout&) override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] std::shared_ptr<RHI::I_Texture> CreateTexture(const RHI::TextureDescriptor&) override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] std::shared_ptr<RHI::I_Sampler> CreateSampler(const RHI::SamplerDescriptor&) override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] std::unique_ptr<RHI::I_CommandEncoder> BeginRenderPass(const RHI::RenderPassDescriptor&) override { throw std::logic_error("unused"); }

	/**
	 * @brief The fake queue, which only says whether it loads files
	 */
	[[nodiscard]] RHI::I_UploadQueue& GetUploadQueue() override { return _uploadQueue; }

	/**
	 * @brief A cache that keeps nothing: these tests create no pipeline
	 */
	[[nodiscard]] RHI::I_PipelineCache& GetPipelineCache() override { return _pipelineCache; }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() override { throw std::logic_error("unused"); }

	/**
	 * @brief Not used by these tests
	 */
	[[nodiscard]] Types::ClipConvention GetClipConvention() const override { throw std::logic_error("unused"); }

	/**
	 * @brief True for the formats given to the constructor, and records the question
	 */
	[[nodiscard]] bool SupportsTextureFormat(const PixelFormat format) const override {
		asked.push_back(format);
		return std::ranges::find(_supported, format) != _supported.end();
	}

	/// Every format asked about, in order
	mutable std::vector<PixelFormat> asked{};

private:
	std::vector<PixelFormat> _supported;
	FakeUploadQueue _uploadQueue;
	RHI::NullPipelineCache _pipelineCache;
};

/**
 * @brief Test fixture for BakedTexture
 * @details No GPU: the files are parsed and transcoded on the CPU. Parse logs every refusal, so the logger is up
 */
class BakedTextureTest: public ::testing::Test {
protected:
	/**
	 * @brief Initializes the logger
	 */
	void SetUp() override { Tools::Log::Init(); }
};

}

// ============================================================================
// Transcoding from several threads
// ============================================================================

/**
 * @brief Test that eight workers transcoding at once all get the same texture
 * @details First in the file on purpose: the transcoder's tables are filled by the first transcode of the process, and
 *			this is the moment several threads can reach it together. Without the guard in BakedTexture.cpp that is a
 *			data race (ThreadSanitizer sees it); with it, every thread gets a whole, identical texture
 */
TEST_F(BakedTextureTest, Parse_UastcOnEightThreadsAtOnce_GivesTheSameTexture) {
	const auto bytes = ReadBaked(UastcSrgb);
	ASSERT_FALSE(bytes.empty()) << "missing " << UastcSrgb;

	std::vector<std::optional<BakedTexture>> results(8);
	{
		std::vector<std::jthread> threads;
		for (auto& result: results)
			threads.emplace_back([&bytes, &result] { result = BakedTexture::Parse(bytes, "threads", PixelFormat::BC7RGBAUnorm); });
	}

	for (const auto& result: results) {
		ASSERT_TRUE(result.has_value());
		EXPECT_EQ(result->levels, results.front()->levels);
	}
}

// ============================================================================
// UASTC files
// ============================================================================

/**
 * @brief Test that a UASTC color file asked for BC7 becomes BC7 sRGB: the target gives the blocks, the file the curve
 */
TEST_F(BakedTextureTest, Parse_UastcSrgbToBc7_IsBc7Srgb) {
	const auto texture = BakedTexture::Parse(ReadBaked(UastcSrgb), UastcSrgb, PixelFormat::BC7RGBAUnorm);

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->format, PixelFormat::BC7RGBAUnormSrgb);
	EXPECT_EQ(texture->width, 8u);
	EXPECT_EQ(texture->height, 8u);
	EXPECT_EQ(texture->mipLevelCount, 4u);
	EXPECT_EQ(texture->levels.size(), BlockChainSize);
}

/**
 * @brief Test that a UASTC data file asked for BC7 stays linear
 */
TEST_F(BakedTextureTest, Parse_UastcLinearToBc7_IsBc7Unorm) {
	const auto texture = BakedTexture::Parse(ReadBaked(UastcLinear), UastcLinear, PixelFormat::BC7RGBAUnorm);

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->format, PixelFormat::BC7RGBAUnorm);
	EXPECT_EQ(texture->levels.size(), BlockChainSize);
}

/**
 * @brief Test that the same file asked for BC3 - what macOS's OpenGL samples - becomes BC3 sRGB, the same size as BC7
 */
TEST_F(BakedTextureTest, Parse_UastcSrgbToBc3_IsBc3Srgb) {
	const auto texture = BakedTexture::Parse(ReadBaked(UastcSrgb), UastcSrgb, PixelFormat::BC3RGBAUnorm);

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->format, PixelFormat::BC3RGBAUnormSrgb);
	EXPECT_EQ(texture->levels.size(), BlockChainSize);
}

/**
 * @brief Test that the same file asked for ASTC - what Apple GPUs sample - becomes ASTC 4x4 sRGB, the same size again
 */
TEST_F(BakedTextureTest, Parse_UastcSrgbToAstc_IsAstcSrgb) {
	const auto texture = BakedTexture::Parse(ReadBaked(UastcSrgb), UastcSrgb, PixelFormat::ASTC4x4RGBAUnorm);

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->format, PixelFormat::ASTC4x4RGBAUnormSrgb);
	EXPECT_EQ(texture->levels.size(), BlockChainSize);
}

/**
 * @brief Test that an sRGB target is taken as its plain twin: the file, not the caller, says whether texels are color
 * @details A data file asked for BC7 sRGB still comes out linear - normals read through the sRGB curve would be wrong
 */
TEST_F(BakedTextureTest, Parse_SrgbTarget_TheFileDecidesTheCurve) {
	const auto color = BakedTexture::Parse(ReadBaked(UastcSrgb), UastcSrgb, PixelFormat::BC7RGBAUnormSrgb);
	const auto data = BakedTexture::Parse(ReadBaked(UastcLinear), UastcLinear, PixelFormat::BC7RGBAUnormSrgb);

	ASSERT_TRUE(color.has_value());
	ASSERT_TRUE(data.has_value());
	EXPECT_EQ(color->format, PixelFormat::BC7RGBAUnormSrgb);
	EXPECT_EQ(data->format, PixelFormat::BC7RGBAUnorm);
}

/**
 * @brief Test that UASTC decoded to RGBA8 is close to the image it was encoded from, alpha included
 * @details The raw file holds the same chain without any encoding, so it is the reference. UASTC is lossy: each
 *			channel may move a little, never far - 3 on this image. An image whose colors do not lie on a line inside a
 *			block (red along x, green along y) moves much more, up to 31: no block format can follow it
 */
TEST_F(BakedTextureTest, Parse_UastcToRgba8_IsCloseToTheSource) {
	const auto decoded = BakedTexture::Parse(ReadBaked(UastcSrgb), UastcSrgb, PixelFormat::RGBA8Unorm);
	const auto source = BakedTexture::Parse(ReadBaked(RawSrgb), RawSrgb, PixelFormat::RGBA8Unorm);

	ASSERT_TRUE(decoded.has_value());
	ASSERT_TRUE(source.has_value());
	EXPECT_EQ(decoded->format, PixelFormat::RGBA8UnormSrgb);
	ASSERT_EQ(decoded->levels.size(), Rgba8ChainSize);

	int worst = 0;
	for (std::size_t i = 0; i < 256; ++i)
		worst = std::max(worst, std::abs(std::to_integer<int>(decoded->levels[i]) - std::to_integer<int>(source->levels[i])));
	EXPECT_LE(worst, 4) << "the largest difference of a channel in level 0";

	EXPECT_EQ(std::to_integer<int>(decoded->levels[3]), 255); // top-left texel
	EXPECT_NEAR(std::to_integer<int>(decoded->levels[(7 * 8 * 4) + 3]), 128, 1); // bottom-left texel
}

/**
 * @brief Test that a UASTC file asked for a format UASTC is not transcoded to is refused, not guessed at
 */
TEST_F(BakedTextureTest, Parse_UastcToAnUnsupportedFormat_IsRefused) {
	const auto bytes = ReadBaked(UastcSrgb);

	EXPECT_FALSE(BakedTexture::Parse(bytes, "depth", PixelFormat::Depth32Float).has_value());
	EXPECT_FALSE(BakedTexture::Parse(bytes, "none", PixelFormat::None).has_value());
}

// ============================================================================
// Raw files
// ============================================================================

/**
 * @brief Test that a raw file is copied as it is, whatever the transcode format says: there is nothing to transcode
 */
TEST_F(BakedTextureTest, Parse_RawSrgb_IsRgba8SrgbWhateverTheTarget) {
	const auto texture = BakedTexture::Parse(ReadBaked(RawSrgb), RawSrgb, PixelFormat::BC7RGBAUnorm);

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->format, PixelFormat::RGBA8UnormSrgb);
	EXPECT_EQ(texture->mipLevelCount, 4u);
	EXPECT_EQ(texture->levels.size(), Rgba8ChainSize);
}

/**
 * @brief Test that the levels come out level 0 first: the file keeps the smallest first
 * @details Texel (0, 0) of the source is (16, 64, 240, 255); the 1x1 level is the average of the whole image, nothing
 *			like it. Read from the wrong end, level 0 would start with the 1x1 texel
 */
TEST_F(BakedTextureTest, Parse_RawLinear_PutsLevelZeroFirst) {
	const auto texture = BakedTexture::Parse(ReadBaked(RawLinear), RawLinear, PixelFormat::RGBA8Unorm);

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->format, PixelFormat::RGBA8Unorm);
	EXPECT_EQ(std::to_integer<int>(texture->levels[0]), 16);
	EXPECT_EQ(std::to_integer<int>(texture->levels[1]), 64);
	EXPECT_EQ(std::to_integer<int>(texture->levels[2]), 240);
	EXPECT_EQ(std::to_integer<int>(texture->levels[3]), 255);
}

// ============================================================================
// GPU-ready copies
// ============================================================================

/**
 * @brief Test that a GPU-ready copy holds exactly the texels the UASTC file becomes at load time, in both formats
 * @details The tool transcodes with the same libktx call Parse makes: the copy is a load-time transcode done at build
 *			time, not another encoding. A device gets the same texture whichever of the two files it reads
 */
TEST_F(BakedTextureTest, Parse_GpuReadyCopy_MatchesTheLoadTimeTranscode) {
	const auto astcAtLoad = BakedTexture::Parse(ReadBaked(UastcSrgb), UastcSrgb, PixelFormat::ASTC4x4RGBAUnorm);
	const auto astcBaked = BakedTexture::Parse(ReadBaked(AstcSrgb), AstcSrgb, PixelFormat::RGBA8Unorm);
	const auto bc7AtLoad = BakedTexture::Parse(ReadBaked(UastcSrgb), UastcSrgb, PixelFormat::BC7RGBAUnorm);
	const auto bc7Baked = BakedTexture::Parse(ReadBaked(Bc7Srgb), Bc7Srgb, PixelFormat::RGBA8Unorm);

	ASSERT_TRUE(astcAtLoad and astcBaked and bc7AtLoad and bc7Baked);
	EXPECT_EQ(astcBaked->format, PixelFormat::ASTC4x4RGBAUnormSrgb);
	EXPECT_EQ(astcBaked->levels, astcAtLoad->levels);
	EXPECT_EQ(bc7Baked->format, PixelFormat::BC7RGBAUnormSrgb);
	EXPECT_EQ(bc7Baked->levels, bc7AtLoad->levels);
}

/**
 * @brief Test that a linear copy keeps its curve: data stays data in the GPU's format too
 */
TEST_F(BakedTextureTest, Parse_AstcLinearCopy_IsAstcUnorm) {
	const auto texture = BakedTexture::Parse(ReadBaked(AstcLinear), AstcLinear, PixelFormat::BC7RGBAUnorm);

	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(texture->format, PixelFormat::ASTC4x4RGBAUnorm);
}

/**
 * @brief Test that the layout of a GPU-ready copy describes the file: each level, where the index says, is the level
 *		  Parse reads, byte for byte
 * @details The proof that the offsets are right: what a file upload would load from them is the texture Parse builds
 */
TEST_F(BakedTextureTest, Layout_AstcCopy_PointsAtEveryLevel) {
	const auto bytes = ReadBaked(AstcSrgb);
	ASSERT_FALSE(bytes.empty()) << "missing " << AstcSrgb;

	const auto layout = BakedTextureLayout::Read(std::span(bytes).first(std::min<std::size_t>(bytes.size(), BakedTextureLayout::HeadSize)), AstcSrgb);
	const auto texture = BakedTexture::Parse(bytes, AstcSrgb, PixelFormat::RGBA8Unorm);

	ASSERT_TRUE(layout.has_value());
	ASSERT_TRUE(texture.has_value());
	EXPECT_EQ(layout->width, 8u);
	EXPECT_EQ(layout->height, 8u);
	EXPECT_EQ(layout->mipLevelCount, 4u);
	EXPECT_EQ(layout->format, PixelFormat::ASTC4x4RGBAUnormSrgb);
	ASSERT_EQ(layout->levels.size(), 4u);

	std::vector<std::byte> fromLayout;
	for (const auto& level: layout->levels) {
		ASSERT_LE(level.offset + level.size, bytes.size());
		fromLayout.insert(fromLayout.end(), bytes.begin() + static_cast<std::ptrdiff_t>(level.offset),
			bytes.begin() + static_cast<std::ptrdiff_t>(level.offset + level.size));
	}
	EXPECT_EQ(fromLayout, texture->levels);
}

/**
 * @brief Test that a raw RGBA8 file has a layout too: nothing to transcode, so the GPU can load it as it is
 */
TEST_F(BakedTextureTest, Layout_RawFile_IsRgba8) {
	const auto layout = BakedTextureLayout::Read(ReadBaked(RawSrgb), RawSrgb);

	ASSERT_TRUE(layout.has_value());
	EXPECT_EQ(layout->format, PixelFormat::RGBA8UnormSrgb);
	EXPECT_EQ(layout->levels.front().size, 256u);
	EXPECT_EQ(layout->levels.back().size, 4u);
}

/**
 * @brief Test that a UASTC file has no layout: its format is UNDEFINED and its levels are zstd, both for Parse to undo
 */
TEST_F(BakedTextureTest, Layout_UastcFile_IsRefused) {
	EXPECT_FALSE(BakedTextureLayout::Read(ReadBaked(UastcSrgb), UastcSrgb).has_value());
}

/**
 * @brief Test that a head that is not KTX 2.0, cut inside the header or inside the level index, is refused
 */
TEST_F(BakedTextureTest, Layout_BrokenHead_IsRefused) {
	auto bytes = ReadBaked(AstcSrgb);
	ASSERT_GT(bytes.size(), 200u);

	EXPECT_FALSE(BakedTextureLayout::Read(std::span(bytes).first(60), "header").has_value());
	EXPECT_FALSE(BakedTextureLayout::Read(std::span(bytes).first(80 + 24 * 2), "index").has_value());

	bytes[5] = std::byte{'1'};
	EXPECT_FALSE(BakedTextureLayout::Read(bytes, "KTX 1").has_value());
}

/**
 * @brief Test that a level index whose length does not match the level is refused before any GPU reads it
 * @details Byte 88 is the low byte of level 0's byteLength (the index starts at 80, byteOffset first)
 */
TEST_F(BakedTextureTest, Layout_LevelOfTheWrongSize_IsRefused) {
	auto bytes = ReadBaked(AstcSrgb);
	ASSERT_GT(bytes.size(), 200u);
	bytes[88] = std::byte{0x20};

	EXPECT_FALSE(BakedTextureLayout::Read(bytes, "wrong size").has_value());
}

// ============================================================================
// Refused files
// ============================================================================

/**
 * @brief Test that empty bytes, and bytes without the KTX 2.0 identifier, are refused
 */
TEST_F(BakedTextureTest, Parse_NotAKtx2File_IsRefused) {
	auto bytes = ReadBaked(UastcSrgb);
	bytes[5] = std::byte{'1'}; // «KTX 10»: the first version of the format

	EXPECT_FALSE(BakedTexture::Parse(bytes, "KTX 1", PixelFormat::BC7RGBAUnorm).has_value());
	EXPECT_FALSE(BakedTexture::Parse({}, "empty", PixelFormat::BC7RGBAUnorm).has_value());
}

/**
 * @brief Test that a file cut short is refused, whether the cut falls in the header or in the levels
 */
TEST_F(BakedTextureTest, Parse_CutShort_IsRefused) {
	const auto bytes = ReadBaked(UastcSrgb);
	ASSERT_GT(bytes.size(), 100u);

	EXPECT_FALSE(BakedTexture::Parse(std::span(bytes).first(40), "header", PixelFormat::BC7RGBAUnorm).has_value());
	EXPECT_FALSE(BakedTexture::Parse(std::span(bytes).first(bytes.size() - 10), "levels", PixelFormat::BC7RGBAUnorm).has_value());
}

// ============================================================================
// Choosing the format
// ============================================================================

/**
 * @brief Test that a device sampling ASTC gets ASTC, asked first - before BC7, which an Apple GPU samples as well
 */
TEST_F(BakedTextureTest, ChooseTranscodeFormat_AstcDevice_IsAstc) {
	const FakeGraphicDevice device({PixelFormat::BC7RGBAUnorm, PixelFormat::ASTC4x4RGBAUnorm});

	EXPECT_EQ(BakedTexture::ChooseTranscodeFormat(device), PixelFormat::ASTC4x4RGBAUnorm);
	EXPECT_EQ(device.asked, std::vector{PixelFormat::ASTC4x4RGBAUnorm});
}

/**
 * @brief Test that a device sampling BC7 and not ASTC - an Intel or AMD Mac, a PC - gets BC7
 */
TEST_F(BakedTextureTest, ChooseTranscodeFormat_Bc7Device_IsBc7) {
	const FakeGraphicDevice device({PixelFormat::BC3RGBAUnorm, PixelFormat::BC7RGBAUnorm});

	EXPECT_EQ(BakedTexture::ChooseTranscodeFormat(device), PixelFormat::BC7RGBAUnorm);
	EXPECT_EQ(device.asked, (std::vector{PixelFormat::ASTC4x4RGBAUnorm, PixelFormat::BC7RGBAUnorm}));
}

/**
 * @brief Test that a device without BC7 - macOS's OpenGL - gets BC3
 */
TEST_F(BakedTextureTest, ChooseTranscodeFormat_Bc3Device_IsBc3) {
	const FakeGraphicDevice device({PixelFormat::BC3RGBAUnorm});

	EXPECT_EQ(BakedTexture::ChooseTranscodeFormat(device), PixelFormat::BC3RGBAUnorm);
}

/**
 * @brief Test that a device sampling no block format gets RGBA8, the format every device has
 */
TEST_F(BakedTextureTest, ChooseTranscodeFormat_NoBlockFormat_IsRgba8) {
	const FakeGraphicDevice device({});

	EXPECT_EQ(BakedTexture::ChooseTranscodeFormat(device), PixelFormat::RGBA8Unorm);
	EXPECT_EQ(device.asked, (std::vector{PixelFormat::ASTC4x4RGBAUnorm, PixelFormat::BC7RGBAUnorm, PixelFormat::BC3RGBAUnorm}));
}

/**
 * @brief Test that a queue without file uploads gets no GPU-ready format, and its device is not even asked
 * @details Read through the CPU, a GPU-ready copy is twice the bytes of the UASTC file for one transcode saved
 */
TEST_F(BakedTextureTest, ChooseGpuReadyFormat_NoFileUploads_IsNothing) {
	FakeGraphicDevice device({PixelFormat::ASTC4x4RGBAUnorm, PixelFormat::BC7RGBAUnorm}, false);

	EXPECT_EQ(BakedTexture::ChooseGpuReadyFormat(device), std::nullopt);
	EXPECT_TRUE(device.asked.empty());
}

/**
 * @brief Test that a device with file uploads gets ASTC first, BC7 without ASTC, and nothing with BC3 alone
 * @details No copy is baked in BC3: a GPU with BC3 and not BC7 reads the UASTC file
 */
TEST_F(BakedTextureTest, ChooseGpuReadyFormat_FollowsTheDevice) {
	FakeGraphicDevice apple({PixelFormat::ASTC4x4RGBAUnorm, PixelFormat::BC7RGBAUnorm});
	FakeGraphicDevice desktop({PixelFormat::BC7RGBAUnorm, PixelFormat::BC3RGBAUnorm});
	FakeGraphicDevice old({PixelFormat::BC3RGBAUnorm});

	EXPECT_EQ(BakedTexture::ChooseGpuReadyFormat(apple), PixelFormat::ASTC4x4RGBAUnorm);
	EXPECT_EQ(BakedTexture::ChooseGpuReadyFormat(desktop), PixelFormat::BC7RGBAUnorm);
	EXPECT_EQ(BakedTexture::ChooseGpuReadyFormat(old), std::nullopt);
}

/**
 * @brief Test the copy's path: the rule ce_get_baked_texture_name writes the files by, sRGB or not
 */
TEST_F(BakedTextureTest, GetGpuReadyPath_AddsTheFormatBeforeTheExtension) {
	EXPECT_EQ(BakedTexture::GetGpuReadyPath("resources://Textures/Logo.ktx2", PixelFormat::ASTC4x4RGBAUnorm), "resources://Textures/Logo.astc.ktx2");
	EXPECT_EQ(BakedTexture::GetGpuReadyPath("resources://Textures/Logo.ktx2", PixelFormat::ASTC4x4RGBAUnormSrgb), "resources://Textures/Logo.astc.ktx2");
	EXPECT_EQ(BakedTexture::GetGpuReadyPath("resources://Models/Rock.v2.ktx2", PixelFormat::BC7RGBAUnorm), "resources://Models/Rock.v2.bc7.ktx2");
}

/**
 * @brief Test that a format no copy is baked in, or a path that is not a .ktx2, gives an empty path
 */
TEST_F(BakedTextureTest, GetGpuReadyPath_NoCopy_IsEmpty) {
	EXPECT_EQ(BakedTexture::GetGpuReadyPath("resources://Textures/Logo.ktx2", PixelFormat::BC3RGBAUnorm), "");
	EXPECT_EQ(BakedTexture::GetGpuReadyPath("resources://Textures/Logo.ktx2", PixelFormat::RGBA8Unorm), "");
	EXPECT_EQ(BakedTexture::GetGpuReadyPath("resources://Textures/Logo.png", PixelFormat::ASTC4x4RGBAUnorm), "");
}
