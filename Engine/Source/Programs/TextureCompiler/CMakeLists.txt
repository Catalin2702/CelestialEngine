#
# Module: CelestialEngine/Engine/Source/Programs/TextureCompiler
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-12-08
# Updated by: Catalin Chirosca
# Updated: 2026-12-09
#

cmake_minimum_required(VERSION 4.1)

project(CE_TextureCompiler LANGUAGES CXX VERSION 1.0.1)

# region Headers

set(HEADERS
	src/include/CelestialEngine/TextureCompiler/Ktx2Writer.hpp
	src/include/CelestialEngine/TextureCompiler/MipChain.hpp
)

# endregion

# region Sources

set(SOURCES
	src/source/CelestialEngine/TextureCompiler/Ktx2Writer.cpp
	src/source/CelestialEngine/TextureCompiler/main.cpp
	src/source/CelestialEngine/TextureCompiler/MipChain.cpp
)

# endregion

# The shader compiler's sibling: a program of the engine with its own main(), run during the build to turn an
# application's images into the textures it ships (the images of ce_configure_application's CONTENT). The same rule
# holds: no engine dylib, so CE_Vars for the integer types and nothing else of Types
add_executable(CE_TextureCompiler
	${HEADERS}
	${SOURCES}
)

set_target_properties(CE_TextureCompiler PROPERTIES
	LINKER_LANGUAGE CXX
)

target_include_directories(CE_TextureCompiler PRIVATE
	src/include
)

# The levels of a mip chain are computed on std::jthread (CE_Async is a dylib, which a build-time program cannot load).
# Part of libc on macOS, -pthread elsewhere: Threads::Threads is the portable way to ask for either
find_package(Threads REQUIRED)

# stb decodes the source image and computes the smaller levels, libktx writes the file. Both static or header-only, so
# the executable is self-contained
target_link_libraries(CE_TextureCompiler PRIVATE
	CE_Config
	CE_Vars
	CE_Vendor_Ktx
	CE_Vendor_Stb
	Threads::Threads
)


# <build>/Out/<config>/Programs/: beside the shader compiler
ce_set_output_subdirectory(CE_TextureCompiler Programs)
