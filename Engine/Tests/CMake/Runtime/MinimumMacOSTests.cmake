#
# Module: CelestialEngine/Engine/Tests/CMake/Runtime
# File: MinimumMacOSTests.cmake
# Created by: Catalin Chirosca
# Created: 2026-12-11
# Updated by: Catalin Chirosca
# Updated: 2026-12-11
#

# CEMinimumMacOS.cmake (the Macs the engine runs on: Apple Silicon, the minimum macOS, the vcpkg overlay triplet), run
# as a script. It stops with FATAL_ERROR on an architecture other than arm64, so every case runs it in a process of its
# own: this same file, called back with RESOLVE_MACOS=ON, includes it and prints the results on one line that the case
# then parses. The overlay triplet is written into the case's own folder, given as the binary dir.
#
# The file reads the host (CMAKE_HOST_APPLE and its architecture): on anything but an Apple Silicon Mac there is
# nothing to check, and an Intel host cannot be pretended here

# CMAKE_OSX_ARCHITECTURES becomes a cache entry, as it would be on a real configure line. It comes in as TEST_ARCHITECTURES
# with ',' for ';': a ';' does not survive the two argument lists it goes through on its way here
if (RESOLVE_MACOS)
	if (DEFINED TEST_ARCHITECTURES)
		string(REPLACE "," ";" architectures "${TEST_ARCHITECTURES}")
		set(CMAKE_OSX_ARCHITECTURES "${architectures}" CACHE STRING "" FORCE)
	endif ()
	set(CMAKE_BINARY_DIR "${CASE_DIR}")
	include("${CE_ENGINE_CMAKE_DIR}/CEMinimumMacOS.cmake")
	message(STATUS "ARCHITECTURES=${CMAKE_OSX_ARCHITECTURES}|DEPLOYMENT=${CMAKE_OSX_DEPLOYMENT_TARGET}|")
	return()
endif ()

include("${SUPPORT_DIR}/Expect.cmake")

cmake_host_system_information(RESULT hostArch QUERY OS_PLATFORM)
if (NOT CMAKE_HOST_APPLE OR NOT hostArch MATCHES "^(arm64|aarch64)$")
	message(STATUS "MinimumMacOSTests: not an Apple Silicon Mac, nothing to check")
	return()
endif ()

# Runs the file in <name>'s own folder, with the extra -D arguments; sets <prefix>_EXIT, _OUTPUT, _ARCHITECTURES,
# _DEPLOYMENT and _DIR (the folder the triplet is written into)
function(resolve prefix name)
	set(caseDir "${WORK_DIR}/${name}")
	file(MAKE_DIRECTORY "${caseDir}")
	run_cmake_script(run "${CMAKE_CURRENT_LIST_FILE}"
		-DRESOLVE_MACOS=ON
		"-DCASE_DIR=${caseDir}"
		"-DCE_ENGINE_CMAKE_DIR=${CE_ENGINE_CMAKE_DIR}"
		${ARGN})
	set(${prefix}_EXIT "${run_EXIT}" PARENT_SCOPE)
	set(${prefix}_OUTPUT "${run_OUTPUT}" PARENT_SCOPE)
	set(${prefix}_DIR "${caseDir}" PARENT_SCOPE)
	foreach (field IN ITEMS ARCHITECTURES DEPLOYMENT)
		set(value "")
		if (run_OUTPUT MATCHES "${field}=([^|]*)\\|")
			set(value "${CMAKE_MATCH_1}")
		endif ()
		set(${prefix}_${field} "${value}" PARENT_SCOPE)
	endforeach ()
endfunction()

# Nothing given: arm64, the default minimum, and an arm64-osx overlay triplet for it - and no x64 one
resolve(r default)
expect_equal("${r_EXIT}" "0" "CEMinimumMacOS.cmake with no option should pass\n${r_OUTPUT}")
expect_equal("${r_ARCHITECTURES}" "arm64" "the architecture is pinned to arm64")
expect_equal("${r_DEPLOYMENT}" "27.0" "the default minimum macOS")
if (NOT EXISTS "${r_DIR}/vcpkg-triplets/arm64-osx.cmake")
	message(FATAL_ERROR "no arm64-osx overlay triplet in ${r_DIR}/vcpkg-triplets\n${r_OUTPUT}")
endif ()
if (EXISTS "${r_DIR}/vcpkg-triplets/x64-osx.cmake")
	message(FATAL_ERROR "an x64-osx overlay triplet was written: the engine is never built for an Intel Mac")
endif ()
file(READ "${r_DIR}/vcpkg-triplets/arm64-osx.cmake" triplet)
expect_match("${triplet}" "set\\(VCPKG_TARGET_ARCHITECTURE arm64\\)" "the triplet's architecture")
expect_match("${triplet}" "set\\(VCPKG_OSX_ARCHITECTURES arm64\\)" "the triplet's macOS architectures")
expect_match("${triplet}" "set\\(VCPKG_OSX_DEPLOYMENT_TARGET \"27.0\"\\)" "the triplet's minimum macOS")

# arm64 asked for explicitly is the same build
resolve(r explicit "-DTEST_ARCHITECTURES=arm64")
expect_equal("${r_EXIT}" "0" "CMAKE_OSX_ARCHITECTURES=arm64 should pass\n${r_OUTPUT}")
expect_equal("${r_ARCHITECTURES}" "arm64" "an explicit arm64 is kept")

# A minimum of the caller's is kept, and reaches the triplet
resolve(r minimum "-DCMAKE_OSX_DEPLOYMENT_TARGET=27.1")
expect_equal("${r_EXIT}" "0" "CMAKE_OSX_DEPLOYMENT_TARGET=27.1 should pass\n${r_OUTPUT}")
expect_equal("${r_DEPLOYMENT}" "27.1" "a given minimum is kept")
file(READ "${r_DIR}/vcpkg-triplets/arm64-osx.cmake" triplet)
expect_match("${triplet}" "set\\(VCPKG_OSX_DEPLOYMENT_TARGET \"27.1\"\\)" "the triplet follows the given minimum")

# An Intel build, or a universal one, is refused with a message that says why
# (the words of FATAL_ERROR's message, which CMake wraps at any space)
set(refusal "built[ \t\r\n]+for[ \t\r\n]+arm64[ \t\r\n]+\\(Apple[ \t\r\n]+Silicon\\)[ \t\r\n]+only")
resolve(r intel "-DTEST_ARCHITECTURES=x86_64")
if (r_EXIT EQUAL 0)
	message(FATAL_ERROR "CMAKE_OSX_ARCHITECTURES=x86_64 should be refused")
endif ()
expect_match("${r_OUTPUT}" "${refusal}" "the refusal of x86_64 says why")

resolve(r universal "-DTEST_ARCHITECTURES=arm64,x86_64")
if (r_EXIT EQUAL 0)
	message(FATAL_ERROR "a universal CMAKE_OSX_ARCHITECTURES should be refused")
endif ()
expect_match("${r_OUTPUT}" "${refusal}" "the refusal of a universal build says why")
