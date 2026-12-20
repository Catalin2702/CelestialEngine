#
# Module: CelestialEngine/Engine/Tests/CMake/Runtime
# File: SubmodulesTests.cmake
# Created by: Catalin Chirosca
# Created: 2026-12-20
# Updated by: Catalin Chirosca
# Updated: 2026-12-20
#

# ce_require_submodule (Engine/CMake/CESubmodules.cmake), run as a script on fake ThirdParty folders: a checked-out
# submodule goes through, a missing one stops the configure step with the git command that fetches it. A failed check
# stops with FATAL_ERROR, which fails the test.
#
# A refusal also stops with FATAL_ERROR, which would end this script with it: those cases run this same file again in a
# process of its own (RUN_DIR set), and check its exit code and its message

include("${CE_ENGINE_CMAKE_DIR}/CESubmodules.cmake")
include("${SUPPORT_DIR}/Expect.cmake")

# The second process: one call, which is expected to stop the script
if (DEFINED RUN_DIR)
	ce_require_submodule("${RUN_DIR}" "${RUN_FILE}")
	return()
endif ()

# Runs one refused case in a process of its own: it must fail, with a message matching <regex>. CMake wraps the text of
# an error at about 80 columns, so the spaces and line breaks are folded into one space before matching
function(expect_refused what regex)
	run_cmake_script(run "${CMAKE_CURRENT_LIST_FILE}"
		"-DCE_ENGINE_CMAKE_DIR=${CE_ENGINE_CMAKE_DIR}"
		"-DSUPPORT_DIR=${SUPPORT_DIR}"
		${ARGN})
	if (run_EXIT EQUAL 0)
		message(FATAL_ERROR "${what}: expected the configure step to stop, it went on\n${run_OUTPUT}")
	endif ()
	string(REGEX REPLACE "[ \t\r\n]+" " " folded "${run_OUTPUT}")
	expect_match("${folded}" "${regex}" "${what}: wrong message")
endfunction()

# Checked out: the file is there, nothing happens - also when it sits in a subfolder of the submodule
file(WRITE "${WORK_DIR}/ThirdParty/Lib/lib/lib.h" "")
ce_require_submodule("${WORK_DIR}/ThirdParty/Lib/lib" lib.h)
file(WRITE "${WORK_DIR}/ThirdParty/Deep/deep/include/deep.h" "")
ce_require_submodule("${WORK_DIR}/ThirdParty/Deep/deep" include/deep.h)

# Never initialised: the empty folder git leaves. The message names the submodule and the missing file, and the command
# runs git from the folder that holds it, on the submodule's own name
file(MAKE_DIRECTORY "${WORK_DIR}/ThirdParty/Empty/empty")
expect_refused("ce_require_submodule: an empty folder"
	"The git submodule 'empty' is not checked out: .*/ThirdParty/Empty/empty/empty\\.h is missing.* git -C \"[^\"]*/ThirdParty/Empty\" submodule update --init -- empty "
	"-DRUN_DIR=${WORK_DIR}/ThirdParty/Empty/empty" "-DRUN_FILE=empty.h")

# Not even the folder: the same answer
expect_refused("ce_require_submodule: no folder"
	"The git submodule 'gone' is not checked out"
	"-DRUN_DIR=${WORK_DIR}/ThirdParty/Gone/gone" "-DRUN_FILE=gone.h")

# Files there, but not the one asked for: a folder that is not empty is not enough
file(WRITE "${WORK_DIR}/ThirdParty/Partial/partial/README.md" "")
expect_refused("ce_require_submodule: a folder without the file"
	"partial/partial\\.h is missing"
	"-DRUN_DIR=${WORK_DIR}/ThirdParty/Partial/partial" "-DRUN_FILE=partial.h")
