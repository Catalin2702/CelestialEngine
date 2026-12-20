#
# Module: CelestialEngine/Engine/CMake
# File: CESubmodules.cmake
# Created by: Catalin Chirosca
# Created: 2026-12-20
# Updated by: Catalin Chirosca
# Updated: 2026-12-20
#

# The libraries the engine takes as git submodules (Engine/ThirdParty/<Library>/<folder>, listed in .gitmodules) are not
# fetched by a plain "git clone": git leaves their folders empty until "git submodule update --init" fills them. Without
# a check, the configure step stops far from the cause, inside the wrapper that reads them ("Cannot find source file:
# imgui.cpp", "does not contain a CMakeLists.txt file"). Included by CelestialEngineMacros.cmake

include_guard(GLOBAL)

# ce_require_submodule(<dir> <file>)
#
# Stops the configure step when the submodule checked out at <dir> is missing, with the git command that fetches it.
# <file> is a path, relative to <dir>, that the library always has - the first one its wrapper reads: a file rather than
# "is the folder empty", because the folder of a submodule never initialised exists. The command is written for the
# folder that holds <dir>, so it is right wherever the engine sits, at the top of a repository or inside another one
function (ce_require_submodule dir file)
	if (EXISTS "${dir}/${file}")
		return()
	endif ()

	cmake_path(GET dir PARENT_PATH _ce_parent)
	cmake_path(GET dir FILENAME _ce_name)

	message(FATAL_ERROR
		"The git submodule '${_ce_name}' is not checked out: ${dir}/${file} is missing. Fetch it with\n"
		"  git -C \"${_ce_parent}\" submodule update --init -- ${_ce_name}\n"
		"or clone the repository with --recurse-submodules"
	)
endfunction ()
