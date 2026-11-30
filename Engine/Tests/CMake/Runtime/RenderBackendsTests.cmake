#
# Module: CelestialEngine/Engine/Tests/CMake/Runtime
# File: RenderBackendsTests.cmake
# Created by: Catalin Chirosca
# Created: 2026-11-30
# Updated by: Catalin Chirosca
# Updated: 2026-11-30
#

# CERenderBackends.cmake (CE_RENDER_BACKENDS -> the resolved backends, the default, the derived window backends and the
# vcpkg features), run as a script. The file is a top-level include that stops with FATAL_ERROR on a bad selection, so
# every case runs it in a process of its own: this same file, called back with RESOLVE_BACKENDS=ON, includes it and
# prints the results on one line that the case then parses.
#
# The OS is the host's (the file reads CMAKE_HOST_*): the expectations that depend on it are guarded the same way.

# CE_RENDER_BACKENDS comes in with -D: a plain set() here would not do, because the file's set(... CACHE ...) replaces
# a normal variable of the same name here (seen under cmake -P), while a -D value is a cache entry it keeps.
if (RESOLVE_BACKENDS)
	include("${CE_ENGINE_CMAKE_DIR}/CERenderBackends.cmake")
	message(STATUS "RESOLVED=${CE_RENDER_RESOLVED_BACKENDS}|DEFAULT=${CE_RENDER_DEFAULT_BACKEND}|GLFW=${CE_WINDOW_GLFW}|COCOA=${CE_WINDOW_COCOA}|FEATURES=${VCPKG_MANIFEST_FEATURES}|")
	return()
endif ()

include("${SUPPORT_DIR}/Expect.cmake")

# Resolves <selection>; sets <prefix>_EXIT and <prefix>_OUTPUT, and on success <prefix>_RESOLVED, _DEFAULT, _GLFW,
# _COCOA and _FEATURES.
function(resolve prefix selection)
	# A ';' would split the -D argument in two on its way through the argument list: written as the ',' the file
	# accepts as the same separator.
	string(REPLACE ";" "," selection "${selection}")
	run_cmake_script(run "${CMAKE_CURRENT_LIST_FILE}"
		-DRESOLVE_BACKENDS=ON
		"-DCE_RENDER_BACKENDS=${selection}"
		"-DCE_ENGINE_CMAKE_DIR=${CE_ENGINE_CMAKE_DIR}")
	set(${prefix}_EXIT "${run_EXIT}" PARENT_SCOPE)
	set(${prefix}_OUTPUT "${run_OUTPUT}" PARENT_SCOPE)
	foreach (field IN ITEMS RESOLVED DEFAULT GLFW COCOA FEATURES)
		set(value "")
		if (run_OUTPUT MATCHES "${field}=([^|]*)\\|")
			set(value "${CMAKE_MATCH_1}")
		endif ()
		set(${prefix}_${field} "${value}" PARENT_SCOPE)
	endforeach ()
endfunction()

# Resolves <selection> and checks it succeeds with the given backends and default.
function(expect_backends selection backends default)
	resolve(r "${selection}")
	expect_equal("${r_EXIT}" "0" "CE_RENDER_BACKENDS='${selection}' should resolve\n${r_OUTPUT}")
	expect_equal("${r_RESOLVED}" "${backends}" "CE_RENDER_BACKENDS='${selection}': resolved backends")
	expect_equal("${r_DEFAULT}" "${default}" "CE_RENDER_BACKENDS='${selection}': default backend")
endfunction()

# Resolves <selection> and checks it is refused with a message matching <regex>.
function(expect_refused selection regex)
	resolve(r "${selection}")
	if (r_EXIT EQUAL 0)
		message(FATAL_ERROR "CE_RENDER_BACKENDS='${selection}' should be refused, it resolved to '${r_RESOLVED}'")
	endif ()
	expect_match("${r_OUTPUT}" "${regex}" "CE_RENDER_BACKENDS='${selection}': refusal message")
endfunction()

# Everywhere: the names are case-insensitive, commas separate like semicolons, spaces and empty entries are ignored, and
# a backend listed twice keeps its first position. OpenGL is implemented and available on every OS.
expect_backends("OpenGL" "OpenGL" "OpenGL")
expect_backends("opengl" "OpenGL" "OpenGL")
expect_backends(" OPENGL , ,OpenGL" "OpenGL" "OpenGL")

# Everywhere: unknown names, an empty selection and a known but unimplemented backend are refused, each with its reason.
expect_refused("Foo" "'Foo' is not a graphics backend")
expect_refused("" "selects no graphics backend")
expect_refused(",," "selects no graphics backend")
expect_refused("DirectX11" "DirectX11 is not (available on|implemented yet)")

# The OpenGL selection derives GLFW, no Cocoa, and the vcpkg features of both its third parties.
resolve(gl "OpenGL")
expect_equal("${gl_GLFW}" "ON" "OpenGL: GLFW window")
expect_equal("${gl_COCOA}" "OFF" "OpenGL: no Cocoa window")
expect_equal("${gl_FEATURES}" "opengl;glfw" "OpenGL: vcpkg features")

if (CMAKE_HOST_APPLE)
	# All = OpenGL then Metal: a plain launch stays on GLFW + OpenGL. All and Native expand in place, so a backend
	# named before them becomes the default.
	expect_backends("All" "OpenGL;Metal" "OpenGL")
	expect_backends("Metal;All" "Metal;OpenGL" "Metal")
	expect_backends("metal,opengl" "Metal;OpenGL" "Metal")
	expect_backends("Native" "Metal" "Metal")
	expect_refused("Vulkan" "Vulkan is not implemented yet")

	# Metal alone: Cocoa only, and no vcpkg feature - a Metal-only build never installs glad or GLFW.
	resolve(metal "Metal")
	expect_equal("${metal_GLFW}" "OFF" "Metal: no GLFW window")
	expect_equal("${metal_COCOA}" "ON" "Metal: Cocoa window")
	expect_equal("${metal_FEATURES}" "" "Metal: no vcpkg feature")
else ()
	expect_refused("Metal" "Metal is not available on")
endif ()
