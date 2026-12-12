//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Shader/Platforms/Mac/Metal
// File: MetalMissingShaderTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-12
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include <CelestialEngine/RHI/Device/Platforms/Mac/Metal/MetalGraphicDevice.hpp>
#include <CelestialEngine/RHI/Pipeline/I_PipelineState.hpp>
#include <CelestialEngine/RHI/Pipeline/PipelineDescriptor.hpp>
#include <CelestialEngine/RHI/Shader/Platforms/Mac/Metal/MetalShaderLibrary.hpp>
#include <CelestialEngine/RHI/Shader/Platforms/Mac/Metal/MetalShaderModule.hpp>
#include <CelestialEngine/RHI/Shader/ShaderModuleDescriptor.hpp>
#include <CelestialEngine/Tools/Log/Log.hpp>

#include <Metal/Metal.hpp>

#include <gtest/gtest.h>

#include <memory>

using namespace CE;

namespace {

/**
 * @brief Test fixture for a package without its shaders: every answer is an empty one, none is an exception
 * @details The tests never mount engine://, so the bundled Main.metallib is missing for real. Skipped where Metal has
 *			no device
 */
class MetalMissingShaderTest: public ::testing::Test {
protected:
	/**
	 * @brief Starts the logger, which every failure goes to, and opens the system's default device
	 */
	void SetUp() override {
		Tools::Log::Init();

		nativeDevice = NS::TransferPtr(MTL::CreateSystemDefaultDevice());
		if (not nativeDevice)
			GTEST_SKIP() << "No Metal device on this machine";
	}

	/**
	 * @brief Shuts the logger down
	 */
	void TearDown() override { Tools::Log::Shutdown(); }

protected:
	NS::SharedPtr<MTL::Device> nativeDevice;
};

}

/**
 * @brief Test that a library whose file does not exist is empty, whether the path is given or the bundled one
 */
TEST_F(MetalMissingShaderTest, Library_MissingFile_IsInvalid) {
	const RHI::MetalShaderLibrary given{nativeDevice.get(), "/nowhere/Missing.metallib"};
	EXPECT_FALSE(given.IsValid());
	EXPECT_TRUE(given.GetAllShaderFunctions().empty());

	const RHI::MetalShaderLibrary bundled{nativeDevice.get()};
	EXPECT_FALSE(bundled.IsValid());
}

/**
 * @brief Test that a module whose function is not in the library is invalid
 */
TEST_F(MetalMissingShaderTest, Module_UnknownFunction_IsInvalid) {
	const RHI::MetalShaderLibrary library;
	const RHI::MetalShaderModule shaderModule{library, {.stage = Types::ShaderType::Vertex, .name = "Missing"}};

	EXPECT_FALSE(shaderModule.IsValid());
}

/**
 * @brief Test that a device without its shader library is built, and answers null for the modules and their pipeline
 */
TEST_F(MetalMissingShaderTest, Device_WithoutItsLibrary_AnswersNull) {
	std::unique_ptr<RHI::MetalGraphicDevice> device;
	ASSERT_NO_THROW(device = std::make_unique<RHI::MetalGraphicDevice>());

	RHI::PipelineDescriptor descriptor{};
	descriptor.vertexShader = device->CreateShaderModule({.stage = Types::ShaderType::Vertex, .name = "Vertex"});
	descriptor.fragmentShader = device->CreateShaderModule({.stage = Types::ShaderType::Fragment, .name = "Fragment"});

	EXPECT_EQ(descriptor.vertexShader, nullptr);
	EXPECT_EQ(descriptor.fragmentShader, nullptr);
	EXPECT_EQ(device->CreatePipelineState(descriptor), nullptr);
}
