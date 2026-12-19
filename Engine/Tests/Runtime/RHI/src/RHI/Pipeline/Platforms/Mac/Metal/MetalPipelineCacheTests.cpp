//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Pipeline/Platforms/Mac/Metal
// File: MetalPipelineCacheTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-19
// Updated by: Catalin Chirosca
// Updated: 2026-12-19
//

#include <CelestialEngine/IO/FileSystem/FileSystem.hpp>
#include <CelestialEngine/RHI/Pipeline/Platforms/Mac/Metal/MetalPipelineCache.hpp>
#include <CelestialEngine/Tools/Tools.hpp>

#include <Metal/Metal.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <format>
#include <string>
#include <string_view>

using namespace CE;
using RHI::MetalPipelineCache;
using RHI::Detail::GetMetalPipelineManifestPath;
using RHI::Detail::MakeMetalPipelineManifest;
using RHI::Detail::ReadMetalPipelineArchiveCount;

namespace {

/// The key the tests' archives are built for
constexpr std::string_view Key = "test-key|shaders-1|gpu-1|macos-27";

/// A pipeline small enough to compile from source in the test: a triangle in clip space, painted one colour
constexpr auto TriangleSource = R"(
#include <metal_stdlib>
using namespace metal;

vertex float4 triangleVertex(uint id [[vertex_id]]) {
	const float2 positions[3] = { float2(-1.0, -1.0), float2(3.0, -1.0), float2(-1.0, 3.0) };
	return float4(positions[id], 0.0, 1.0);
}

fragment half4 triangleFragment() {
	return half4(1.0, 0.5, 0.25, 1.0);
}
)";

}

/**
 * @class MetalPipelineCacheTest
 * @brief Every test gets a cache:// of its own, in a temporary folder
 * @details FileSystem::Initialize is never called: it would mount the real user folders, and these tests write into
 *			cache://
 */
class MetalPipelineCacheTest: public ::testing::Test {
protected:
	void SetUp() override {
		Tools::Log::Init();

		const auto* const test = ::testing::UnitTest::GetInstance()->current_test_info();
		directory = std::filesystem::temp_directory_path() / std::format("CE_MetalPipelineCacheTests_{}", test->name());
		std::filesystem::remove_all(directory);
		std::filesystem::create_directories(directory);
		ASSERT_TRUE(IO::FileSystem::Mount(IO::CACHE_MOUNT, directory, IO::MountAccess::ReadWrite).has_value());
	}

	void TearDown() override {
		IO::FileSystem::Unmount(IO::CACHE_MOUNT);
		std::filesystem::remove_all(directory);
	}

	/**
	 * @brief Writes the manifest by hand, byte for byte
	 * @param text Its content
	 */
	void WriteManifest(const std::string_view text) const {
		ASSERT_TRUE(IO::FileSystem::WriteText(GetMetalPipelineManifestPath(), text).has_value());
	}

	std::filesystem::path directory;
};

// =============================================================================
// Manifest Tests
// =============================================================================

/**
 * @brief Test that the manifest lives in cache://, where nothing is the only copy of anything
 */
TEST_F(MetalPipelineCacheTest, ManifestPath_IsInCacheMount) {
	EXPECT_TRUE(GetMetalPipelineManifestPath().starts_with("cache://"));
}

/**
 * @brief Test that the manifest is the key, then the count, one per line
 */
TEST_F(MetalPipelineCacheTest, MakeManifest_KeyThenCount) {
	EXPECT_EQ(MakeMetalPipelineManifest("abc", 3), "abc\n3\n");
}

/**
 * @brief Test that what Save writes is what the next run reads: the bug where every run read 0 back
 */
TEST_F(MetalPipelineCacheTest, ReadArchiveCount_WrittenManifest_RoundTrips) {
	for (const u32 count : {1U, 2U, 7U, MetalPipelineCache::MAX_ARCHIVES}) {
		WriteManifest(MakeMetalPipelineManifest(Key, count));
		EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), count) << "count " << count;
	}
}

/**
 * @brief Test that no manifest - the first run, or a cache the system emptied - is no archive
 */
TEST_F(MetalPipelineCacheTest, ReadArchiveCount_NoManifest_IsZero) {
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 0U);
}

/**
 * @brief Test that a manifest of another key - other shaders, GPU or macOS - is no archive
 */
TEST_F(MetalPipelineCacheTest, ReadArchiveCount_OtherKey_IsZero) {
	WriteManifest(MakeMetalPipelineManifest("another-key", 4));
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 0U);
}

/**
 * @brief Test that a key that only starts like today's is another key
 */
TEST_F(MetalPipelineCacheTest, ReadArchiveCount_KeyPrefix_IsZero) {
	WriteManifest(MakeMetalPipelineManifest(std::format("{}-longer", Key), 4));
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 0U);

	WriteManifest(MakeMetalPipelineManifest(Key.substr(0, Key.size() - 1), 4));
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 0U);
}

/**
 * @brief Test that a manifest with no line break - cut short - is no archive
 */
TEST_F(MetalPipelineCacheTest, ReadArchiveCount_NoLineBreak_IsZero) {
	WriteManifest(Key);
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 0U);
}

/**
 * @brief Test that a count that is missing, not a number, negative or too large for a u32 is no archive
 */
TEST_F(MetalPipelineCacheTest, ReadArchiveCount_BadCount_IsZero) {
	for (const std::string_view count : {"", "\n", "abc\n", "-1\n", "99999999999999999999\n"}) {
		WriteManifest(std::format("{}\n{}", Key, count));
		EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 0U) << "count '" << count << "'";
	}
}

/**
 * @brief Test that an empty manifest is no archive
 */
TEST_F(MetalPipelineCacheTest, ReadArchiveCount_EmptyManifest_IsZero) {
	WriteManifest("");
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 0U);
}

/**
 * @brief Test that with no cache:// mounted the count is 0, and nothing throws
 */
TEST_F(MetalPipelineCacheTest, ReadArchiveCount_NoCacheMount_IsZero) {
	IO::FileSystem::Unmount(IO::CACHE_MOUNT);
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 0U);
}

// =============================================================================
// Real Device Tests
// =============================================================================

/**
 * @class MetalPipelineCacheDeviceTest
 * @brief The cache on the system's default device, with a pipeline compiled from source
 */
class MetalPipelineCacheDeviceTest: public MetalPipelineCacheTest {
protected:
	void SetUp() override {
		MetalPipelineCacheTest::SetUp();
		if (HasFatalFailure())
			return;

		device = NS::TransferPtr(MTL::CreateSystemDefaultDevice());
		if (not device)
			GTEST_SKIP() << "No Metal device on this machine";

		NS::Error* error = nullptr;
		library = NS::TransferPtr(device->newLibrary(NS::String::string(TriangleSource, NS::UTF8StringEncoding), nullptr, &error));
		ASSERT_TRUE(library) << (error ? error->localizedDescription()->utf8String() : "no reason given");

		vertexFunction = NS::TransferPtr(library->newFunction(NS::String::string("triangleVertex", NS::UTF8StringEncoding)));
		fragmentFunction = NS::TransferPtr(library->newFunction(NS::String::string("triangleFragment", NS::UTF8StringEncoding)));
		ASSERT_TRUE(vertexFunction and fragmentFunction);
	}

	/**
	 * @brief A complete descriptor of the triangle, rendering to BGRA8
	 * @return NS::SharedPtr<MTL::RenderPipelineDescriptor> A fresh one: the cache sets its binary archives
	 */
	[[nodiscard]] NS::SharedPtr<MTL::RenderPipelineDescriptor> MakeDescriptor() const {
		auto descriptor = NS::TransferPtr(MTL::RenderPipelineDescriptor::alloc()->init());
		descriptor->setVertexFunction(vertexFunction.get());
		descriptor->setFragmentFunction(fragmentFunction.get());
		descriptor->colorAttachments()->object(0)->setPixelFormat(MTL::PixelFormatBGRA8Unorm);
		return descriptor;
	}

	/**
	 * @brief Builds the triangle's pipeline through a cache, failing the test if it cannot
	 * @param cache The cache
	 */
	void MakePipeline(MetalPipelineCache& cache) const {
		NS::Error* error = nullptr;
		const auto descriptor = MakeDescriptor();
		const auto pipeline = cache.MakeRenderPipeline(descriptor.get(), &error);
		ASSERT_TRUE(pipeline) << (error ? error->localizedDescription()->utf8String() : "no reason given");
	}

	NS::SharedPtr<MTL::Device> device;
	NS::SharedPtr<MTL::Library> library;
	NS::SharedPtr<MTL::Function> vertexFunction;
	NS::SharedPtr<MTL::Function> fragmentFunction;
};

/**
 * @brief Test that the first run compiles, and that the same pipeline asked twice in a run is compiled once
 */
TEST_F(MetalPipelineCacheDeviceTest, FirstRun_CompilesOnce) {
	MetalPipelineCache cache(device.get(), std::string(Key));
	MakePipeline(cache);
	MakePipeline(cache);

	EXPECT_EQ(cache.GetStats().missCount, 1U);
	EXPECT_EQ(cache.GetStats().hitCount, 1U);
}

/**
 * @brief Test that Save writes archive 0 and a manifest that counts it
 */
TEST_F(MetalPipelineCacheDeviceTest, Save_WritesArchiveAndManifest) {
	MetalPipelineCache cache(device.get(), std::string(Key));
	MakePipeline(cache);
	cache.Save();

	EXPECT_TRUE(std::filesystem::exists(directory / "MetalPipelines.0.archive"));
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 1U);
}

/**
 * @brief Test that the next run takes the pipeline from the archive, compiling nothing, and writes nothing new
 * @details The run that reported "3 compiled" at every start: the manifest was there, but read back as 0
 */
TEST_F(MetalPipelineCacheDeviceTest, SecondRun_LoadsFromArchive) {
	{
		MetalPipelineCache first(device.get(), std::string(Key));
		MakePipeline(first);
		first.Save();
	}

	MetalPipelineCache second(device.get(), std::string(Key));
	MakePipeline(second);
	EXPECT_EQ(second.GetStats().hitCount, 1U);
	EXPECT_EQ(second.GetStats().missCount, 0U);

	second.Save();
	EXPECT_FALSE(std::filesystem::exists(directory / "MetalPipelines.1.archive"));
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 1U);
}

/**
 * @brief Test that another key leaves the archives unread: the pipeline is compiled again
 */
TEST_F(MetalPipelineCacheDeviceTest, OtherKey_Compiles) {
	{
		MetalPipelineCache first(device.get(), std::string(Key));
		MakePipeline(first);
		first.Save();
	}

	MetalPipelineCache second(device.get(), "another-key");
	MakePipeline(second);
	EXPECT_EQ(second.GetStats().hitCount, 0U);
	EXPECT_EQ(second.GetStats().missCount, 1U);
}

/**
 * @brief Test that a manifest naming a missing archive makes the cache start again, compiling rather than failing
 */
TEST_F(MetalPipelineCacheDeviceTest, MissingArchive_StartsAgain) {
	WriteManifest(MakeMetalPipelineManifest(Key, 2));

	MetalPipelineCache cache(device.get(), std::string(Key));
	MakePipeline(cache);
	EXPECT_EQ(cache.GetStats().missCount, 1U);

	cache.Save();
	EXPECT_TRUE(std::filesystem::exists(directory / "MetalPipelines.0.archive"));
	EXPECT_EQ(ReadMetalPipelineArchiveCount(Key), 1U);
}

/**
 * @brief Test that an empty key turns the cache off: it compiles, and Save writes nothing
 */
TEST_F(MetalPipelineCacheDeviceTest, EmptyKey_IsOff) {
	MetalPipelineCache cache(device.get(), "");
	MakePipeline(cache);
	cache.Save();

	EXPECT_EQ(cache.GetStats().missCount, 1U);
	EXPECT_FALSE(std::filesystem::exists(directory / "MetalPipelines.0.archive"));
	EXPECT_FALSE(IO::FileSystem::Exists(GetMetalPipelineManifestPath()));
}
