#
# Module: CelestialEngine/Engine/Tests/Programs/ShaderCompiler
# File: ShaderCompilerTests.cmake
# Created by: Catalin Chirosca
# Created: 2026-11-30
# Updated by: Catalin Chirosca
# Updated: 2026-11-30
#

# CE_ShaderCompiler run as the build runs it, as a script (cmake -P), on small inputs of its own: a shader that compiles
# to every output, one with an error, one whose extension names no stage. They check the program's contract with the
# build - an exit code, the files it promises and a readable message - which the engine's shaders alone never exercise,
# since they compile. Every case runs even when an earlier one fails; the failures are reported together at the end,
# and a FATAL_ERROR is what fails the test.
#
# Inputs (-D): SHADER_COMPILER (the executable), DATA_DIR (the inputs), WORK_DIR (a scratch folder, wiped first).

foreach (variable IN ITEMS SHADER_COMPILER DATA_DIR WORK_DIR)
	if (NOT DEFINED ${variable})
		message(FATAL_ERROR "ShaderCompilerTests: ${variable} is not set (pass it with -D)")
	endif ()
endforeach ()

set(failures "")

# Runs the compiler with the given arguments; sets <prefix>_exit and <prefix>_output (stdout and stderr together, the
# way a build log shows them).
function(run_compiler prefix)
	execute_process(
		COMMAND "${SHADER_COMPILER}" ${ARGN}
		RESULT_VARIABLE exitCode
		OUTPUT_VARIABLE output
		ERROR_VARIABLE output
	)
	set(${prefix}_exit "${exitCode}" PARENT_SCOPE)
	set(${prefix}_output "${output}" PARENT_SCOPE)
endfunction()

# Records a failure of case <name> without stopping, so one broken case does not hide the others.
# A function, not a macro: a macro pastes its arguments into its body as text, and the compiler's output may hold quotes.
function(fail name reason)
	list(APPEND failures "${name}: ${reason}")
	set(failures "${failures}" PARENT_SCOPE)
	message(STATUS "[  FAILED  ] ${name}")
endfunction()

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

# ValidShader: exit code 0 and every requested output written.
run_compiler(valid
	--input "${DATA_DIR}/Valid.vert"
	--spirv "${WORK_DIR}/Valid.spv"
	--msl "${WORK_DIR}/Valid.metal"
	--glsl "${WORK_DIR}/Valid.glsl"
	--reflection "${WORK_DIR}/Valid.reflect"
)
set(missing "")
foreach (output IN ITEMS Valid.spv Valid.metal Valid.glsl Valid.reflect)
	if (NOT EXISTS "${WORK_DIR}/${output}")
		list(APPEND missing "${output}")
	endif ()
endforeach ()
if (NOT valid_exit EQUAL 0)
	fail(ValidShader "exit code ${valid_exit}, expected 0\n${valid_output}")
elseif (missing)
	list(JOIN missing ", " missing)
	fail(ValidShader "not written: ${missing}")
else ()
	message(STATUS "[       OK ] ValidShader")
endif ()

# BrokenShader: a non-zero exit code, and a diagnostic that names the file and the line, the way compiler errors do, so
# a build log points straight at it.
run_compiler(broken --input "${DATA_DIR}/Broken.frag" --spirv "${WORK_DIR}/Broken.spv")
if (broken_exit EQUAL 0)
	fail(BrokenShader "exit code 0, expected a failure")
elseif (NOT broken_output MATCHES "Broken\\.frag:[0-9]+")
	fail(BrokenShader "the message does not name Broken.frag:<line>\n${broken_output}")
else ()
	message(STATUS "[       OK ] BrokenShader")
endif ()

# UnknownStage: a non-zero exit code, and a message saying the extension names no stage.
run_compiler(unknown --input "${DATA_DIR}/Unknown.comp" --spirv "${WORK_DIR}/Unknown.spv")
if (unknown_exit EQUAL 0)
	fail(UnknownStage "exit code 0, expected a failure")
elseif (NOT unknown_output MATCHES "does not name a stage")
	fail(UnknownStage "the message does not say the extension names no stage\n${unknown_output}")
else ()
	message(STATUS "[       OK ] UnknownStage")
endif ()

file(REMOVE_RECURSE "${WORK_DIR}")

if (failures)
	list(JOIN failures "\n" report)
	message(FATAL_ERROR "ShaderCompilerTests: failed\n${report}")
endif ()

message(STATUS "ShaderCompilerTests: passed")
