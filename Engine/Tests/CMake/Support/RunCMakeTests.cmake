#
# Module: CelestialEngine/Engine/Tests/CMake/Support
# File: RunCMakeTests.cmake
# Created by: Catalin Chirosca
# Created: 2026-11-30
# Updated by: Catalin Chirosca
# Updated: 2026-11-30
#

# Runs one suite of CMake tests: every *.cmake file at the top of SUITE_DIR, in name order, each in its own cmake -P
# process - a FATAL_ERROR in one test file stops that file only, and its variables never leak into the next. Prints one
# line per file, gtest style, and fails at the end with the list of the files that failed and their output.
#
# Inputs (-D): SUITE_NAME, SUITE_DIR, SUPPORT_DIR, CE_ENGINE_CMAKE_DIR, WORK_DIR. Each test file receives the last three,
# plus its own WORK_DIR (<WORK_DIR>/<file name>), wiped before it runs.

foreach (variable IN ITEMS SUITE_NAME SUITE_DIR SUPPORT_DIR CE_ENGINE_CMAKE_DIR WORK_DIR)
	if (NOT DEFINED ${variable})
		message(FATAL_ERROR "RunCMakeTests: ${variable} is not set (pass it with -D)")
	endif ()
endforeach ()

file(GLOB testFiles LIST_DIRECTORIES false "${SUITE_DIR}/*.cmake")
list(SORT testFiles)

# A suite that finds nothing is a mistake (a wrong folder, files renamed away), not a pass.
if (NOT testFiles)
	message(FATAL_ERROR "${SUITE_NAME}: no test file in ${SUITE_DIR}")
endif ()

set(failures "")
set(report "")

foreach (testFile IN LISTS testFiles)
	get_filename_component(testName "${testFile}" NAME_WE)
	set(testWorkDir "${WORK_DIR}/${testName}")
	file(REMOVE_RECURSE "${testWorkDir}")
	file(MAKE_DIRECTORY "${testWorkDir}")

	execute_process(
		COMMAND "${CMAKE_COMMAND}"
			"-DCE_ENGINE_CMAKE_DIR=${CE_ENGINE_CMAKE_DIR}"
			"-DSUPPORT_DIR=${SUPPORT_DIR}"
			"-DWORK_DIR=${testWorkDir}"
			-P "${testFile}"
		RESULT_VARIABLE exitCode
		OUTPUT_VARIABLE output
		ERROR_VARIABLE output
	)

	if (exitCode EQUAL 0)
		message(STATUS "[       OK ] ${testName}")
		file(REMOVE_RECURSE "${testWorkDir}")
	else ()
		# The work folder is kept: what the test left there is part of the evidence.
		message(STATUS "[  FAILED  ] ${testName}")
		list(APPEND failures "${testName}")
		string(APPEND report "\n--- ${testName} (${testFile})\n${output}")
	endif ()
endforeach ()

list(LENGTH testFiles total)
if (failures)
	list(LENGTH failures failed)
	list(JOIN failures ", " failedNames)
	message(FATAL_ERROR "${SUITE_NAME}: ${failed} of ${total} failed: ${failedNames}${report}")
endif ()

message(STATUS "${SUITE_NAME}: ${total} passed")
