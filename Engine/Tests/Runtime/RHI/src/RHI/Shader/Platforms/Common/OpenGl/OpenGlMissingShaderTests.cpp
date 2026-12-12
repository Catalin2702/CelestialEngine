//
// Module: CelestialEngine/Engine/Tests/Runtime/RHI/Shader/Platforms/Common/OpenGl
// File: OpenGlMissingShaderTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-12
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include <CelestialEngine/RHI/Shader/Platforms/Common/OpenGl/OpenGlShaderModule.hpp>
#include <CelestialEngine/RHI/Shader/ShaderModuleDescriptor.hpp>
#include <CelestialEngine/Tools/Log/Log.hpp>

#include <gtest/gtest.h>

using namespace CE;

namespace {

/**
 * @brief Test fixture for a GLSL file that is not there; no GL context: the file is read before any GL call
 */
class OpenGlMissingShaderTest: public ::testing::Test {
protected:
	/**
	 * @brief Starts the logger, which the failure goes to
	 */
	void SetUp() override { Tools::Log::Init(); }

	/**
	 * @brief Shuts the logger down
	 */
	void TearDown() override { Tools::Log::Shutdown(); }
};

}

/**
 * @brief Test that a module whose file does not exist is invalid, and throws nothing
 */
TEST_F(OpenGlMissingShaderTest, Module_MissingFile_IsInvalid) {
	const RHI::OpenGlShaderModule shaderModule{{.stage = Types::ShaderType::Vertex, .name = "Missing"}};

	EXPECT_FALSE(shaderModule.IsValid());
	EXPECT_EQ(shaderModule.GetShaderId(), 0u);
}
