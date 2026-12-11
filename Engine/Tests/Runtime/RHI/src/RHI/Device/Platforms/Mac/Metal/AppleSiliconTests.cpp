//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Device/Platforms/Mac/Metal
// File: AppleSiliconTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-11
// Updated by: Catalin Chirosca
// Updated: 2026-12-11
//

#include <CelestialEngine/RHI/Conversion/Platforms/Mac/Metal/MetalConversion.hpp>
#include <CelestialEngine/Types/Render/PixelFormat.hpp>

#include <Metal/Metal.hpp>

#include <gtest/gtest.h>

#include <format>

using namespace CE;
using Types::PixelFormat;

namespace {

/**
 * @brief Test fixture for what the Metal backend takes for granted, asked of the machine's real GPU
 * @details The engine runs on Apple Silicon Macs only (CEMinimumMacOS.cmake refuses any other), so the backend asks
 *			none of this at run time: shared storage with no managed fallback, MetalGraphicDevice::SupportsTextureFormat
 *			answered by ToMetal alone. Should a fact ever stop being true, these tests say which. Skipped where Metal
 *			has no device - a virtual machine, a CI runner without a GPU
 */
class AppleSiliconTest: public ::testing::Test {
protected:
	/**
	 * @brief Opens the system's default device, or skips the test without one
	 */
	void SetUp() override {
		device = NS::TransferPtr(MTL::CreateSystemDefaultDevice());
		if (not device)
			GTEST_SKIP() << "No Metal device on this machine";
	}

	/**
	 * @brief Whether the GPU creates a small texture of a format, made the way the engine would use it
	 * @param format A format ToMetal names
	 * @return bool True when the GPU hands the texture back
	 * @details A depth format as a private render target, anything else as a shader-read texture; 4x4, a whole block
	 *			for the compressed formats
	 */
	[[nodiscard]] bool CreatesTexture(const PixelFormat format) const {
		const auto autoreleasePool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());

		const auto descriptor = NS::TransferPtr(MTL::TextureDescriptor::alloc()->init());
		descriptor->setWidth(4);
		descriptor->setHeight(4);
		descriptor->setPixelFormat(RHI::ToMetal(format));
		descriptor->setTextureType(MTL::TextureType2D);
		if (Types::IsDepthFormat(format)) {
			descriptor->setUsage(MTL::TextureUsageRenderTarget);
			descriptor->setStorageMode(MTL::StorageModePrivate);
		}
		else
			descriptor->setUsage(MTL::TextureUsageShaderRead);

		return static_cast<bool>(NS::TransferPtr(device->newTexture(descriptor.get())));
	}

protected:
	NS::SharedPtr<MTL::Device> device;
};

}

// ============================================================================
// The GPU
// ============================================================================

/**
 * @brief Test that the GPU is an Apple Silicon one: unified memory, the Apple7 family or later, BC, no Depth24Stencil8
 */
TEST_F(AppleSiliconTest, Device_IsAppleSilicon) {
	// One memory for CPU and GPU: what makes shared storage the right one for everything the CPU writes
	EXPECT_TRUE(device->hasUnifiedMemory());
	// Apple7 is the M1, the first Apple Silicon Mac: every one since belongs to it as well
	EXPECT_TRUE(device->supportsFamily(MTL::GPUFamilyApple7));
	EXPECT_TRUE(device->supportsBCTextureCompression());
	EXPECT_FALSE(device->isDepth24Stencil8PixelFormatSupported());
}

// ============================================================================
// Formats
// ============================================================================

/**
 * @brief Test that Depth24UnormStencil8 has no Metal name, either way: no Apple Silicon GPU has the format
 */
TEST_F(AppleSiliconTest, ToMetal_Depth24Stencil8_HasNoName) {
	EXPECT_EQ(RHI::ToMetal(PixelFormat::Depth24UnormStencil8), MTL::PixelFormatInvalid);
	EXPECT_EQ(RHI::FromMetal(MTL::PixelFormatDepth24Unorm_Stencil8), PixelFormat::None);

	// The stencil format Metal does have still goes both ways
	EXPECT_EQ(RHI::ToMetal(PixelFormat::Depth32FloatStencil8), MTL::PixelFormatDepth32Float_Stencil8);
	EXPECT_EQ(RHI::FromMetal(MTL::PixelFormatDepth32Float_Stencil8), PixelFormat::Depth32FloatStencil8);
}

/**
 * @brief Test that the GPU creates a texture of every format ToMetal names, and that the name comes back
 * @details What lets MetalGraphicDevice::SupportsTextureFormat be ToMetal(format) != Invalid and nothing more: a format
 *			ToMetal names that this GPU refused would be a format the device claims and cannot create. Every value of
 *			the enum is tried, so a format added later is held to the same rule without touching this test
 */
TEST_F(AppleSiliconTest, ToMetal_EveryNamedFormat_IsCreated) {
	u32 named = 0;
	for (u32 value = 1; value <= 255; ++value) {
		const auto format = static_cast<PixelFormat>(value);
		if (RHI::ToMetal(format) == MTL::PixelFormatInvalid)
			continue;

		++named;
		EXPECT_TRUE(CreatesTexture(format)) << std::format("{}", format);
		EXPECT_EQ(RHI::FromMetal(RHI::ToMetal(format)), format) << std::format("{}", format);
	}

	// The 8-bit, float, packed, depth and BC formats: a loop that named nothing would prove nothing
	EXPECT_GE(named, 20u);
}
