#
# Module: CelestialEngine/Engine/Tests/Programs/ShaderCompiler
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-11-26
# Updated by: Catalin Chirosca
# Updated: 2026-11-30
#

cmake_minimum_required(VERSION 4.1)

# One test for one executable: ShaderCompilerTests.cmake runs CE_ShaderCompiler on its three inputs (a valid shader, a
# broken one, an unknown stage) and reports every case, as a cmake -P script like the CMake tests. $<TARGET_FILE> resolves
# the executable for the configuration ctest -C runs.
add_test(NAME ShaderCompilerTests
	COMMAND ${CMAKE_COMMAND}
		-DSHADER_COMPILER=$<TARGET_FILE:CE_ShaderCompiler>
		-DDATA_DIR=${CMAKE_CURRENT_SOURCE_DIR}/data
		-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/Output
		-P ${CMAKE_CURRENT_SOURCE_DIR}/ShaderCompilerTests.cmake
)

set_tests_properties(ShaderCompilerTests PROPERTIES
	LABELS "Engine;ShaderCompiler"
)
