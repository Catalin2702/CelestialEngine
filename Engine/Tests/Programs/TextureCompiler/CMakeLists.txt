#
# Module: CelestialEngine/Engine/Tests/Programs/TextureCompiler
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-12-08
# Updated by: Catalin Chirosca
# Updated: 2026-12-08
#

cmake_minimum_required(VERSION 4.1)

# One test for one executable, as for the shader compiler: TextureCompilerTests.cmake runs CE_TextureCompiler on its
# inputs (a valid image in both colour spaces, a broken one, a command line without an output) and reports every case
add_test(NAME TextureCompilerTests
	COMMAND ${CMAKE_COMMAND}
		-DTEXTURE_COMPILER=$<TARGET_FILE:CE_TextureCompiler>
		-DDATA_DIR=${CMAKE_CURRENT_SOURCE_DIR}/data
		-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/Output
		-P ${CMAKE_CURRENT_SOURCE_DIR}/TextureCompilerTests.cmake
)

set_tests_properties(TextureCompilerTests PROPERTIES
	LABELS "Engine;TextureCompiler"
)
