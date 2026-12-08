//
// Module: CelestialEngine/Engine/Tests/Runtime/Core/Render/Texture
// File: ImageTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-11-27
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#include <CelestialEngine/Core/Render/Texture/Image.hpp>
#include <CelestialEngine/IO/FileSystem/FileSystem.hpp>
#include <CelestialEngine/Tools/Tools.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <filesystem>
#include <format>
#include <span>
#include <string_view>

using namespace CE;
using IO::FileSystem;
using IO::MountAccess;

namespace fs = std::filesystem;

namespace {

/// A 2x1 PNG, RGB without alpha: a red texel then a green one. Small enough to keep inline, and three channels on
/// purpose, so the test sees the decoder expand it to four
constexpr std::array<unsigned char, 72> TwoTexelRgbPng{
	0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00,
	0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x08, 0x02, 0x00, 0x00, 0x00, 0x7B, 0x40, 0xE8, 0xDD, 0x00, 0x00, 0x00,
	0x0F, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9C, 0x63, 0xF8, 0xCF, 0xC0, 0xC0, 0xF0, 0x9F, 0x01, 0x00, 0x07, 0xFF,
	0x01, 0xFF, 0x01, 0x7F, 0x89, 0xA7, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82,
};

/**
 * @brief Test fixture for Image
 * @details Every test mounts its own temporary directory as "imagetest" and writes the files it decodes through the
 *			file system, the road Image::Load reads them back by. Image::Load logs its failures, so the logger is up
 */
class ImageTest: public ::testing::Test {
protected:
	/**
	 * @brief Initialises the logger and mounts an empty temporary directory of the test's own
	 */
	void SetUp() override {
		Tools::Log::Init();

		const auto* const test = ::testing::UnitTest::GetInstance()->current_test_info();
		_directory = fs::temp_directory_path() / std::format("CE_ImageTests_{}", test->name());
		fs::remove_all(_directory);
		fs::create_directories(_directory);

		ASSERT_TRUE(FileSystem::Mount("imagetest", _directory, MountAccess::ReadWrite).has_value());
	}

	/**
	 * @brief Unmounts the directory, removes it and shuts the logger down
	 */
	void TearDown() override {
		FileSystem::Unmount("imagetest");
		fs::remove_all(_directory);

		Tools::Log::Shutdown();
	}

	/**
	 * @brief Writes a file through the file system, failing the test when it cannot
	 * @param path The virtual path
	 * @param bytes The content
	 */
	static void Write(const std::string_view path, const std::span<const std::byte> bytes) {
		ASSERT_TRUE(FileSystem::WriteBytes(path, bytes).has_value());
	}

protected:
	fs::path _directory;
};

}

/**
 * @brief Test that a PNG is decoded into tightly packed RGBA8 rows, top row first
 * @details The file has three channels: the decoder must still hand back four, with an opaque alpha, because RGBA8 is
 *			the one format the upload path accepts
 */
TEST_F(ImageTest, Load_DecodesAPngIntoRgba8) {
	Write("imagetest://Two.png", std::as_bytes(std::span{TwoTexelRgbPng}));

	const auto image = Core::Image::Load("imagetest://Two.png", Types::ColorSpace::Linear);

	ASSERT_TRUE(image.has_value());
	EXPECT_EQ(image->width, 2u);
	EXPECT_EQ(image->height, 1u);
	EXPECT_EQ(image->format, Types::PixelFormat::RGBA8Unorm);
	ASSERT_EQ(image->pixels.size(), 2u * 1u * 4u);

	constexpr std::array<unsigned char, 8> expected{255, 0, 0, 255, 0, 255, 0, 255};
	for (std::size_t i = 0; i < expected.size(); ++i)
		EXPECT_EQ(std::to_integer<unsigned char>(image->pixels[i]), expected[i]) << "byte " << i;
}

/**
 * @brief Test that the colour space picks the format and leaves the bytes alone
 * @details Srgb and Linear decode to the very same bytes; only the format differs, which is what tells the GPU to
 *			decode the texels when a shader reads them. Converting the bytes on the CPU instead would lose levels in
 *			the darks, which is what the sRGB encoding is there to keep
 */
TEST_F(ImageTest, Load_ColorSpaceChoosesTheFormatNotTheBytes) {
	Write("imagetest://Two.png", std::as_bytes(std::span{TwoTexelRgbPng}));

	const auto colour = Core::Image::Load("imagetest://Two.png", Types::ColorSpace::Srgb);
	const auto data = Core::Image::Load("imagetest://Two.png", Types::ColorSpace::Linear);

	ASSERT_TRUE(colour.has_value());
	ASSERT_TRUE(data.has_value());
	EXPECT_EQ(colour->format, Types::PixelFormat::RGBA8UnormSrgb);
	EXPECT_EQ(data->format, Types::PixelFormat::RGBA8Unorm);
	EXPECT_EQ(colour->pixels, data->pixels);
}

/**
 * @brief Test that a file which is not an image gives nothing, not an exception
 */
TEST_F(ImageTest, Load_NotAnImage_ReturnsNothing) {
	constexpr std::string_view text = "not an image";
	Write("imagetest://Text.png", std::as_bytes(std::span{text}));

	EXPECT_FALSE(Core::Image::Load("imagetest://Text.png", Types::ColorSpace::Srgb).has_value());
}

/**
 * @brief Test that a missing file gives nothing, not an exception
 */
TEST_F(ImageTest, Load_MissingFile_ReturnsNothing) {
	EXPECT_FALSE(Core::Image::Load("imagetest://Missing.png", Types::ColorSpace::Srgb).has_value());
}

/**
 * @brief Test that a path through a mount that does not exist gives nothing
 */
TEST_F(ImageTest, Load_UnknownMount_ReturnsNothing) {
	EXPECT_FALSE(Core::Image::Load("nowhere://Logo.png", Types::ColorSpace::Srgb).has_value());
}

// ============================================================================
// Decode Tests
// ============================================================================

/**
 * @brief Test that bytes already in memory decode like the same file loaded from disk
 * @details What an asynchronous read hands over: Decode must give the same image as Load, with no file system involved
 */
TEST_F(ImageTest, Decode_MatchesLoad) {
	const auto bytes = std::as_bytes(std::span{TwoTexelRgbPng});
	Write("imagetest://Two.png", bytes);

	const auto decoded = Core::Image::Decode(bytes, Types::ColorSpace::Srgb, "TwoTexelRgbPng");
	const auto loaded = Core::Image::Load("imagetest://Two.png", Types::ColorSpace::Srgb);

	ASSERT_TRUE(decoded.has_value());
	ASSERT_TRUE(loaded.has_value());
	EXPECT_EQ(decoded->width, loaded->width);
	EXPECT_EQ(decoded->height, loaded->height);
	EXPECT_EQ(decoded->format, loaded->format);
	EXPECT_EQ(decoded->pixels, loaded->pixels);
}

/**
 * @brief Test that bytes which are not an image decode to nothing, and that nothing at all does too
 */
TEST_F(ImageTest, Decode_NotAnImage_ReturnsNothing) {
	constexpr std::string_view text = "not an image";

	EXPECT_FALSE(Core::Image::Decode(std::as_bytes(std::span{text}), Types::ColorSpace::Srgb, "text").has_value());
	EXPECT_FALSE(Core::Image::Decode({}, Types::ColorSpace::Srgb, "empty").has_value());
}
