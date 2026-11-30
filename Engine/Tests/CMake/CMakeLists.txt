#
# Module: CelestialEngine/Engine/Tests/CMake
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-11-26
# Updated by: Catalin Chirosca
# Updated: 2026-11-30
#

cmake_minimum_required(VERSION 4.1)

# Tests of the engine's own CMake code, run as CMake scripts (cmake -P): they need no compiler and no build, only the
# code under test and a scratch folder. Two suites, one CTest test each:
#   Runtime/       what configures the engine itself (Engine/CMake: CERenderBackends, CelestialEngineMacros, ...);
#   Applications/  what applications and programs are built with (CEApplication.cmake: ce_configure_application and
#                  its helpers).
# RunCMakeTests.cmake runs every *.cmake file at the top of a suite folder, each in its own cmake -P process, and
# reports each one: a new test is a new file there, with no change to this list (Support/ is shared, not a test).
function(ce_add_cmake_test_suite name folder)
	add_test(NAME ${name}
		COMMAND ${CMAKE_COMMAND}
			-DSUITE_NAME=${name}
			-DSUITE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/${folder}
			-DSUPPORT_DIR=${CMAKE_CURRENT_SOURCE_DIR}/Support
			-DCE_ENGINE_CMAKE_DIR=${CE_ENGINE_CMAKE_DIR}
			-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/${folder}
			-P ${CMAKE_CURRENT_SOURCE_DIR}/Support/RunCMakeTests.cmake
	)

	set_tests_properties(${name} PROPERTIES
		LABELS "Engine;CMake"
	)
endfunction()

ce_add_cmake_test_suite(CMakeRuntimeTests Runtime)
ce_add_cmake_test_suite(CMakeApplicationTests Applications)
