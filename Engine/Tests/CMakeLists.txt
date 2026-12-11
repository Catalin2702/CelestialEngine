#
# Module: CelestialEngine/Engine/Tests
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-03-02
# Updated by: Catalin Chirosca
# Updated: 2026-12-11
#

cmake_minimum_required(VERSION 4.1)

# Added by Engine/CMakeLists.txt when CE_BUILD_TESTS is on, so the engine macros (CelestialEngineMacros.cmake) and
# every module target already exist here. The tests belong to the engine: they move with it, and a project that
# includes the engine gets them - or turns them off - through that one option
project(CE_Tests LANGUAGES CXX VERSION 0.5.10)

include("${CE_ENGINE_CMAKE_DIR}/CETestMacros.cmake")

find_package(GTest CONFIG REQUIRED)

enable_testing()

add_subdirectory(Runtime/Async)
add_subdirectory(Runtime/Core)
add_subdirectory(Runtime/Define)
add_subdirectory(Runtime/Events)
add_subdirectory(Runtime/IO)
add_subdirectory(Runtime/RHI)
add_subdirectory(Runtime/Tools)
add_subdirectory(Runtime/Types)
add_subdirectory(Runtime/Utility)

# CE_Native's tests are all Apple's (CE_Apple): elsewhere there is nothing to build, so no target and no CTest test
if (APPLE)
	add_subdirectory(Runtime/Native)
endif ()

# Not modules: the engine's CMake functions, and the programs the build runs
add_subdirectory(CMake)
add_subdirectory(Programs/ShaderCompiler)
add_subdirectory(Programs/TextureCompiler)

# Runs every engine test (each one carries the "Engine" label next to its module's)
add_custom_target(RunEngineTests
	COMMAND ${CMAKE_CTEST_COMMAND} -L Engine --output-on-failure
	WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
	COMMENT "Running all Engine tests..."
	USES_TERMINAL
)
