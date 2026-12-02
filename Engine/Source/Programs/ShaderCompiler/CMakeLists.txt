#
# Module: CelestialEngine/Engine/Source/Programs/ShaderCompiler
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-11-26
# Updated by: Catalin Chirosca
# Updated: 2026-12-02
#

cmake_minimum_required(VERSION 4.1)

project(CE_ShaderCompiler LANGUAGES CXX VERSION 1.0.0)

# region Headers

set(HEADERS
	src/include/CelestialEngine/ShaderCompiler/CrossCompiler.hpp
	src/include/CelestialEngine/ShaderCompiler/Reflection.hpp
	src/include/CelestialEngine/ShaderCompiler/ShaderStage.hpp
	src/include/CelestialEngine/ShaderCompiler/SpirvCompiler.hpp
)

# endregion

# region Sources

set(SOURCES
	src/source/CelestialEngine/ShaderCompiler/CrossCompiler.cpp
	src/source/CelestialEngine/ShaderCompiler/main.cpp
	src/source/CelestialEngine/ShaderCompiler/Reflection.cpp
	src/source/CelestialEngine/ShaderCompiler/ShaderStage.cpp
	src/source/CelestialEngine/ShaderCompiler/SpirvCompiler.cpp
)

# endregion

# A program of the engine, not an application: it has its own main(), no window, no engine module. It runs during the
# build (Engine/Shaders), so it must not need anything the build has not produced yet - linking CE_Tools or CE_Types
# would make it load their dylibs, which on macOS are only copied next to the executables that embed them. CE_Vars is
# the header-only part of Types (u8, u32, ...): no dylib behind it.
add_executable(CE_ShaderCompiler
	${HEADERS}
	${SOURCES}
)

set_target_properties(CE_ShaderCompiler PROPERTIES
	LINKER_LANGUAGE CXX
)

target_include_directories(CE_ShaderCompiler PRIVATE
	src/include
)

# CE_Config for the engine's warnings and C++ standard; the two compilers are static, so the executable is
# self-contained.
target_link_libraries(CE_ShaderCompiler PRIVATE
	CE_Config
	CE_Vars
	CE_Vendor_Glslang
	CE_Vendor_SpirvCross
)

# <build>/Out/<config>/Programs/: beside the applications, apart from them.
ce_set_output_subdirectory(CE_ShaderCompiler Programs)
