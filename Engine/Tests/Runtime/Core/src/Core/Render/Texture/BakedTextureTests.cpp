//
// Module: CelestialEngine/Engine/Tests/Runtime/Core/Render/Texture
// File: BakedTextureTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-09
//

#include <CelestialEngine/Core/Render/Texture/BakedTexture.hpp>
#include <CelestialEngine/RHI/RHI.hpp>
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
using Types::PixelFormat;

namespace {

/// The four files CMakeLists.txt bakes from data/BakedTexture/Gradient.png: 8x8, so 4 levels (8x8, 4x4, 2x2, 1x1). Texel
/// (x, y) is (16 + 32x, 64 + 16x, 240 - 32x), alpha 255 in the top half and 128 in the bottom one: the colour moves
/// along a line, as in most real images, which is what a block's two endpoints can follow
constexpr auto UastcSrgb = "UastcSrgb.ktx2";
constexpr auto UastcLinear = "UastcLinear.ktx2";
constexpr auto RawSrgb = "RawSrgb.ktx2";
constexpr auto RawLinear = "RawLinear.ktx2";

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
 * @class FakeGraphicDevice
 * @brief A device that answers SupportsTextureFormat from a list, and creates nothing
 * @details ChooseTranscodeFormat only asks questions: every other method is outside these tests and throws if reached
 */
class FakeGraphicDevice final: public RHI::I_GraphicDevice {
public:
	/**
	 * @brief A device that samples exactly the given formats
	 */
	explicit FakeGraphicDevice(std::vector<PixelFormat> supported): _supported(std::move(supported)) {}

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
	 * @brief Not used by these tests
	 */
	[[nodiscard]] RHI::I_UploadQueue& GetUploadQueue() override { throw std::logic_error("unused"); }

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
};

/**
 * @brief Test fixture for BakedTexture
 * @details No GPU: the files are parsed and transcoded on the CPU. Parse logs every refusal, so the logger is up
 */
class BakedTextureTest: public ::testing::Test {
protected:
	/**
	 * @brief Initialises the logger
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
 * @brief Test that a UASTC colour file asked for BC7 becomes BC7 sRGB: the target gives the blocks, the file the curve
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
 * @brief Test that an sRGB target is taken as its plain twin: the file, not the caller, says whether texels are colour
 * @details A data file asked for BC7 sRGB still comes out linear - normals read through the sRGB curve would be wrong
 */
TEST_F(BakedTextureTest, Parse_SrgbTarget_TheFileDecidesTheCurve) {
	const auto colour = BakedTexture::Parse(ReadBaked(UastcSrgb), UastcSrgb, PixelFormat::BC7RGBAUnormSrgb);
	const auto data = BakedTexture::Parse(ReadBaked(UastcLinear), UastcLinear, PixelFormat::BC7RGBAUnormSrgb);

	ASSERT_TRUE(colour.has_value());
	ASSERT_TRUE(data.has_value());
	EXPECT_EQ(colour->format, PixelFormat::BC7RGBAUnormSrgb);
	EXPECT_EQ(data->format, PixelFormat::BC7RGBAUnorm);
}

/**
 * @brief Test that UASTC decoded to RGBA8 is close to the image it was encoded from, alpha included
 * @details The raw file holds the same chain without any encoding, so it is the reference. UASTC is lossy: each
 *			channel may move a little, never far - 3 on this image. An image whose colours do not lie on a line inside a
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
 * @brief Test that a device sampling BC7 gets BC7, asked first
 */
TEST_F(BakedTextureTest, ChooseTranscodeFormat_Bc7Device_IsBc7) {
	const FakeGraphicDevice device({PixelFormat::BC3RGBAUnorm, PixelFormat::BC7RGBAUnorm});

	EXPECT_EQ(BakedTexture::ChooseTranscodeFormat(device), PixelFormat::BC7RGBAUnorm);
	EXPECT_EQ(device.asked, std::vector{PixelFormat::BC7RGBAUnorm});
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
	EXPECT_EQ(device.asked, (std::vector{PixelFormat::BC7RGBAUnorm, PixelFormat::BC3RGBAUnorm}));
}
