#
# Module: CelestialEngine/Engine/Tests/Programs/TextureCompiler
# File: TextureCompilerTests.cmake
# Created by: Catalin Chirosca
# Created: 2026-12-08
# Updated by: Catalin Chirosca
# Updated: 2026-12-12
#

# CE_TextureCompiler run as the build runs it, as a script (cmake -P), on small inputs of its own: a 5x3 PNG with
# alpha, baked as UASTC (the default), raw and GPU-ready (ASTC, BC7), as color and as data, a file that is not an image,
# a command line without an output or with an unknown encoding. A 5x3 image
# checks the chain of a texture that is neither square nor a power of two (5x3 -> 2x1 -> 1x1: three levels). The header
# is read back byte by byte - the fields Core::BakedTexture relies on - so a change in what the tool writes fails here
# before it fails at run time. Every case runs even when an earlier one fails; the failures are reported together.
#
# Inputs (-D): TEXTURE_COMPILER (the executable), DATA_DIR (the inputs), WORK_DIR (a scratch folder, wiped first)

foreach (variable IN ITEMS TEXTURE_COMPILER DATA_DIR WORK_DIR)
	if (NOT DEFINED ${variable})
		message(FATAL_ERROR "TextureCompilerTests: ${variable} is not set (pass it with -D)")
	endif ()
endforeach ()

set(failures "")

# Runs the compiler with the given arguments; sets <prefix>_exit and <prefix>_output (stdout and stderr together)
function(run_compiler prefix)
	execute_process(
		COMMAND "${TEXTURE_COMPILER}" ${ARGN}
		RESULT_VARIABLE exitCode
		OUTPUT_VARIABLE output
		ERROR_VARIABLE output
	)
	set(${prefix}_exit "${exitCode}" PARENT_SCOPE)
	set(${prefix}_output "${output}" PARENT_SCOPE)
endfunction()

# Records a failure of case <name> without stopping, so one broken case does not hide the others
function(fail name reason)
	list(APPEND failures "${name}: ${reason}")
	set(failures "${failures}" PARENT_SCOPE)
	message(STATUS "[  FAILED  ] ${name}")
endfunction()

# Reads <length> bytes at <offset> of a file as lower-case hex: a u32 field 43 reads "2b000000", little-endian
function(read_hex file offset length out_var)
	file(READ "${file}" hex OFFSET ${offset} LIMIT ${length} HEX)
	set(${out_var} "${hex}" PARENT_SCOPE)
endfunction()

# Checks the header of a baked 5x3 texture; <format_hex> is the VkFormat field it must hold, <supercompression_hex> the
# supercompression scheme. Sets <prefix>_problem to what is wrong, or to nothing
function(check_header prefix file format_hex supercompression_hex)
	set(problem "")

	read_hex("${file}" 0 12 identifier)
	read_hex("${file}" 12 4 format)
	read_hex("${file}" 20 4 width)
	read_hex("${file}" 24 4 height)
	read_hex("${file}" 40 4 levels)
	read_hex("${file}" 44 4 supercompression)

	if (NOT identifier STREQUAL "ab4b5458203230bb0d0a1a0a")
		string(APPEND problem " identifier ${identifier}, expected «KTX 20»;")
	endif ()
	if (NOT format STREQUAL format_hex)
		string(APPEND problem " vkFormat ${format}, expected ${format_hex};")
	endif ()
	if (NOT width STREQUAL "05000000" OR NOT height STREQUAL "03000000")
		string(APPEND problem " size ${width} x ${height}, expected 5 x 3;")
	endif ()
	if (NOT levels STREQUAL "03000000")
		string(APPEND problem " levelCount ${levels}, expected 3 (5x3, 2x1, 1x1);")
	endif ()
	if (NOT supercompression STREQUAL supercompression_hex)
		string(APPEND problem " supercompression ${supercompression}, expected ${supercompression_hex};")
	endif ()

	set(${prefix}_problem "${problem}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

# Bakes Valid.png with the given options into <output> and checks its header; case <name> passes or fails
function(check_bake name output format_hex supercompression_hex)
	run_compiler(bake --input "${DATA_DIR}/Valid.png" --output "${output}" ${ARGN})
	if (NOT bake_exit EQUAL 0)
		fail(${name} "exit code ${bake_exit}, expected 0\n${bake_output}")
	elseif (NOT EXISTS "${output}")
		fail(${name} "${output} was not written")
	else ()
		check_header(bake "${output}" "${format_hex}" "${supercompression_hex}")
		if (bake_problem)
			fail(${name} "${bake_problem}")
		else ()
			message(STATUS "[       OK ] ${name}")
		endif ()
	endif ()
	set(failures "${failures}" PARENT_SCOPE)
endfunction()

# UastcSrgb: the defaults - color, UASTC. VK_FORMAT_UNDEFINED (0) until transcoded, the color space in the data format
# descriptor; zstd (2), every level. The output folder does not exist yet: the tool creates it, as the build expects
check_bake(UastcSrgb "${WORK_DIR}/Nested/Valid.ktx2" "00000000" "02000000")

# UastcLinear: data - the header is the same, only the descriptor's transfer function differs
check_bake(UastcLinear "${WORK_DIR}/UastcLinear.ktx2" "00000000" "02000000" --color-space linear)

# RawSrgb: --encoding raw - VK_FORMAT_R8G8B8A8_SRGB (43), no supercompression
check_bake(RawSrgb "${WORK_DIR}/RawSrgb.ktx2" "2b000000" "00000000" --encoding raw)

# RawLinear: VK_FORMAT_R8G8B8A8_UNORM (37), the same chain
check_bake(RawLinear "${WORK_DIR}/RawLinear.ktx2" "25000000" "00000000" --encoding raw --color-space linear)

# AstcSrgb: --encoding astc - UASTC transcoded by the tool, VK_FORMAT_ASTC_4x4_SRGB_BLOCK (158), and no supercompression:
# the GPU reads the levels as they are. 5x3 is two blocks by one, the small levels one block each
check_bake(AstcSrgb "${WORK_DIR}/AstcSrgb.ktx2" "9e000000" "00000000" --encoding astc)

# AstcLinear: VK_FORMAT_ASTC_4x4_UNORM_BLOCK (157): the color space moves from the descriptor into the format
check_bake(AstcLinear "${WORK_DIR}/AstcLinear.ktx2" "9d000000" "00000000" --encoding astc --color-space linear)

# Bc7Srgb: VK_FORMAT_BC7_SRGB_BLOCK (146), the copy for desktop GPUs
check_bake(Bc7Srgb "${WORK_DIR}/Bc7Srgb.ktx2" "92000000" "00000000" --encoding bc7)

# Bc7Linear: VK_FORMAT_BC7_UNORM_BLOCK (145)
check_bake(Bc7Linear "${WORK_DIR}/Bc7Linear.ktx2" "91000000" "00000000" --encoding bc7 --color-space linear)

# BrokenImage: a non-zero exit code, a "<file>: error:" line naming the input, and no output left behind for the build
# to mistake for a texture
run_compiler(broken --input "${DATA_DIR}/Broken.png" --output "${WORK_DIR}/Broken.ktx2")
if (broken_exit EQUAL 0)
	fail(BrokenImage "exit code 0, expected a failure")
elseif (NOT broken_output MATCHES "Broken\\.png: error:")
	fail(BrokenImage "the message does not read 'Broken.png: error:'\n${broken_output}")
elseif (EXISTS "${WORK_DIR}/Broken.ktx2")
	fail(BrokenImage "Broken.ktx2 was written anyway")
else ()
	message(STATUS "[       OK ] BrokenImage")
endif ()

# MissingOutput: a command line without --output is refused with the usage
run_compiler(usage --input "${DATA_DIR}/Valid.png")
if (usage_exit EQUAL 0)
	fail(MissingOutput "exit code 0, expected a failure")
elseif (NOT usage_output MATCHES "usage: CE_TextureCompiler")
	fail(MissingOutput "the usage was not printed\n${usage_output}")
else ()
	message(STATUS "[       OK ] MissingOutput")
endif ()

# UnknownEncoding: an encoding the tool does not have is refused with the usage, not taken as the default
run_compiler(encoding --input "${DATA_DIR}/Valid.png" --output "${WORK_DIR}/Etc2.ktx2" --encoding etc2)
if (encoding_exit EQUAL 0)
	fail(UnknownEncoding "exit code 0, expected a failure")
elseif (NOT encoding_output MATCHES "usage: CE_TextureCompiler")
	fail(UnknownEncoding "the usage was not printed\n${encoding_output}")
else ()
	message(STATUS "[       OK ] UnknownEncoding")
endif ()

# UnknownColorSpace: the same for a color space - taken as the default, a misspelt "linear" would bake data as color
run_compiler(space --input "${DATA_DIR}/Valid.png" --output "${WORK_DIR}/Space.ktx2" --color-space lineer)
if (space_exit EQUAL 0)
	fail(UnknownColorSpace "exit code 0, expected a failure")
elseif (NOT space_output MATCHES "usage: CE_TextureCompiler")
	fail(UnknownColorSpace "the usage was not printed\n${space_output}")
else ()
	message(STATUS "[       OK ] UnknownColorSpace")
endif ()

file(REMOVE_RECURSE "${WORK_DIR}")

if (failures)
	list(JOIN failures "\n" report)
	message(FATAL_ERROR "TextureCompilerTests: failed\n${report}")
endif ()

message(STATUS "TextureCompilerTests: passed")
