#
# Module: CelestialEngine/Engine/Tests/CMake/Support
# File: Expect.cmake
# Created by: Catalin Chirosca
# Created: 2026-11-30
# Updated by: Catalin Chirosca
# Updated: 2026-11-30
#

# Checks shared by the CMake tests (include("${SUPPORT_DIR}/Expect.cmake")). A failed check stops the test file with
# FATAL_ERROR, which is what RunCMakeTests.cmake reports as a failure; the message says what was checked and both values.

include_guard(GLOBAL)

# The two strings (a list is a string too) are identical.
function(expect_equal actual expected what)
	if (NOT "${actual}" STREQUAL "${expected}")
		message(FATAL_ERROR "${what}\n  expected: '${expected}'\n  actual:   '${actual}'")
	endif ()
endfunction()

# The string matches the regular expression.
function(expect_match actual regex what)
	if (NOT "${actual}" MATCHES "${regex}")
		message(FATAL_ERROR "${what}\n  expected to match: '${regex}'\n  actual: '${actual}'")
	endif ()
endfunction()

# Runs a CMake script in a process of its own, for code that is expected to stop with FATAL_ERROR (which would end the
# calling test too): sets <prefix>_EXIT and <prefix>_OUTPUT (stdout and stderr together). Extra arguments are passed to
# cmake before -P, typically -D<name>=<value>.
function(run_cmake_script prefix script)
	execute_process(
		COMMAND "${CMAKE_COMMAND}" ${ARGN} -P "${script}"
		RESULT_VARIABLE exitCode
		OUTPUT_VARIABLE output
		ERROR_VARIABLE output
	)
	set(${prefix}_EXIT "${exitCode}" PARENT_SCOPE)
	set(${prefix}_OUTPUT "${output}" PARENT_SCOPE)
endfunction()
