#
# Module: CelestialEngine/Engine/CMake
# File: CEApplication.cmake
# Created by: Catalin Chirosca
# Created: 2026-11-02
# Updated by: Catalin Chirosca
# Updated: 2026-12-20
#

# ce_configure_application(<target>
#       [OUTPUT_NAME <name>]                executable / bundle name, Contents/MacOS/<name> (default: <target>)
#       [BUNDLE_NAME <name>]                CFBundleName, what Finder and the menu bar show (default: OUTPUT_NAME)
#       [BUNDLE_ID <reverse.dns.id>]        CFBundleIdentifier (default: com.celestialengine.<output name, lowercase>)
#       [ASSET_CATALOG <dir.xcassets>]      compiled with actool; must hold an "AppIcon" set (default: none)
#       [INFO_PLIST <template.plist.in>]    default: templates/Info.plist.in next to this file
#       [ENTITLEMENTS <file.plist>]         default: templates/Entitlements.plist next to this file
#       [CONTENT <dir>]                     the application's own files, shipped in Resources/Content (resources://);
#                                           its images baked into KTX 2.0 textures on the way
#       [TEXTURE_FORMATS <format>...]       astc, bc7: beside each baked texture, a GPU-ready copy in that format, read
#                                           straight into the texture by a GPU that samples it (default: none)
#       [NO_ENTRY_POINT]                    the application defines its own main(); EntryPoint.cpp is not added
# )
#
# Turns an executable the application already created into one built on the engine. The application keeps the plain
# CMake part - add_executable() with its sources, target_include_directories(), any target_* of its own - so IDEs see
# a standard target they can edit (CLion's "add to target" works on add_executable, not on a custom function's
# arguments). This call adds what every engine executable needs, so a sandbox, an editor and a game differ only in what
# they pass here and in their own sources:
#
#   add_executable(MyGame src/source/Main.cpp ...)
#   target_include_directories(MyGame PRIVATE src/include)
#   ce_configure_application(MyGame OUTPUT_NAME "My Game" ...)
#
#   - links CE_Engine (and CE_Config);
#   - adds the engine's main() (Engine/Source/Launch/src/source/CelestialEngine/EntryPoint.cpp) to the executable's sources, unless NO_ENTRY_POINT:
#     the application only defines CE::CreateApplicationClient();
#   - macOS: makes the target a MACOSX_BUNDLE - a self-contained .app with Info.plist (two variants: the Metal tooling
#     keys only in the configurations of CE_METAL_TOOLING_CONFIGS), asset catalog, embedded module dylibs in
#     Contents/Frameworks, ad-hoc signature with the entitlements;
#   - bundles the shaders of every compiled-in backend (CE_RENDER_BACKENDS): as bundle resources on macOS, copied into
#     Resources/Engine/Shaders/<API>/ next to the executable elsewhere - Resources/Engine is the engine's, mounted as
#     engine://, and Resources/Content the application's, mounted as resources:// (IO::FileSystem::Initialize);
#   - CONTENT: ships every file of <dir> (subfolders kept, hidden files such as .DS_Store skipped) into
#     Resources/Content, which FileSystem mounts as resources:// - bundle resources on macOS, a copy next to the
#     executable elsewhere. Every image (PNG, JPEG, TGA, BMP) is baked on the way by CE_TextureCompiler into a KTX 2.0
#     texture with its whole mip chain, shipped at the same path with the extension changed - Models/Rock.png becomes
#     resources://Models/Rock.ktx2 - in place of the image. An <image>.texture.json next to an image changes that:
#     { "bake": false } ships it as it is, { "colorSpace": "linear" } bakes it as data (normal maps, masks) rather
#     than color (ce_read_texture_settings). TEXTURE_FORMATS adds, for each texture and each format, a copy
#     already in the GPU's format - Models/Rock.astc.ktx2 - that a loader whose GPU samples ASTC reads instead, with no
#     transcoding: more disk for less work at load time, the trade a per-platform bake makes;
#   - defines CE_APPLICATION_NAME (the OUTPUT_NAME) for the executable's sources: EntryPoint.cpp hands it to the file
#     system, which keeps this application's user data (config://) in a folder of that name; and
#     CE_APPLICATION_DISPLAY_NAME (the BUNDLE_NAME), which EntryPoint.cpp makes the window's title;
#   - Windows/Linux: DLL/ search path for the module libraries;
#   - the result stays where it is built, <build>/Out/<config>/ (no copy elsewhere; distribution is a separate step).
#
# Relative paths are taken from the calling CMakeLists.txt's directory. Requires CelestialEngineMacros.cmake (which
# includes this file) and the engine targets to exist

set(CE_APPLICATION_TEMPLATES_DIR "${CMAKE_CURRENT_LIST_DIR}/templates")

# The configurations whose application bundles carry the Metal developer tooling keys (MetalHudEnabled,
# MetalCaptureEnabled) in their Info.plist. Debug only by default: MetalCaptureEnabled loads GPUToolsCapture into the
# process, which intercepts every Metal call - and OpenGL's, which runs on Metal - so a Release measured with it
# measures the capture layer. A configuration left out still gets the HUD or a capture for one launch, from the
# environment: MTL_HUD_ENABLED=1, MTL_CAPTURE_ENABLED=1. A list, ';' or ',' between the names; empty for none
set(CE_METAL_TOOLING_CONFIGS "Debug" CACHE STRING
	"Configurations whose app bundles carry MetalHudEnabled / MetalCaptureEnabled: Debug, \"Debug,Release\", or empty for none"
)

# ce_get_metal_tooling_condition(<out_var>)
#
# Turns CE_METAL_TOOLING_CONFIGS into the condition of a generator expression, true in the configurations that get the
# keys: $<CONFIG:Debug,Release>, or 0 when the list is empty. Each name must be a configuration of this build
# (CMAKE_CONFIGURATION_TYPES; Debug, Release and Dist when there is none, as in a script), compared without case as
# $<CONFIG> does, and written back in the build's own spelling. Anything else stops the configure step: a misspelt
# "Relase" would match no configuration, and the keys would silently go nowhere. A function of its own so the rule can
# be tested without configuring an application (Engine/Tests/CMake/Applications)
function (ce_get_metal_tooling_condition out_var)
	set(_ce_known ${CMAKE_CONFIGURATION_TYPES})
	if (NOT _ce_known)
		set(_ce_known Debug Release Dist)
	endif ()

	list(TRANSFORM _ce_known TOLOWER OUTPUT_VARIABLE _ce_known_lower)

	string(REPLACE "," ";" _ce_configs "${CE_METAL_TOOLING_CONFIGS}")

	set(_ce_matched "")
	foreach (_ce_config IN LISTS _ce_configs)
		string(STRIP "${_ce_config}" _ce_config)
		if (_ce_config STREQUAL "")
			continue()
		endif ()

		string(TOLOWER "${_ce_config}" _ce_config_lower)
		list(FIND _ce_known_lower "${_ce_config_lower}" _ce_index)
		if (_ce_index EQUAL -1)
			list(JOIN _ce_known ", " _ce_known_text)
			message(FATAL_ERROR "CE_METAL_TOOLING_CONFIGS: '${_ce_config}' is not a configuration of this build (known: ${_ce_known_text})")
		endif ()

		list(GET _ce_known ${_ce_index} _ce_spelled)
		list(APPEND _ce_matched "${_ce_spelled}")
	endforeach ()

	list(REMOVE_DUPLICATES _ce_matched)
	if ("${_ce_matched}" STREQUAL "")
		set(${out_var} "0" PARENT_SCOPE)
		return()
	endif ()

	list(JOIN _ce_matched "," _ce_condition)
	set(${out_var} "$<CONFIG:${_ce_condition}>" PARENT_SCOPE)
endfunction ()

# ce_get_metal_tooling_keys(<out_var>)
#
# The Info.plist fragment the configurations of CE_METAL_TOOLING_CONFIGS get in place of @CE_APP_METAL_TOOLING_KEYS@:
# MetalHudEnabled and MetalCaptureEnabled, both true, indented with one tab like the template's own keys. No line break
# after the last line: the template's own follows the placeholder. A function of its own so the test configures the
# template with the very text the bundles get, instead of a copy of it that could drift
function (ce_get_metal_tooling_keys out_var)
	string(CONCAT _ce_keys
		"\t<key>MetalHudEnabled</key>\n"
		"\t<true/>\n"
		"\t<key>MetalCaptureEnabled</key>\n"
		"\t<true/>"
	)
	set(${out_var} "${_ce_keys}" PARENT_SCOPE)
endfunction ()

# ce_collect_application_content(<dir> <out_var>)
#
# Lists the files of an application's content folder, as paths relative to it, sorted. Hidden files and folders -
# any path component starting with '.' - are left out: .DS_Store, which Finder drops into every folder it opens, would
# otherwise be shipped and sealed into the signed bundle. A function of its own so the rule can be tested without
# configuring an application (Engine/Tests/CMake/Applications)
function (ce_collect_application_content dir out_var)
	# LIST_DIRECTORIES false: only files, the folders are recreated from their paths. CONFIGURE_DEPENDS: a file added to
	# or removed from the folder re-runs the configure step at the next build, so the list never goes stale. It only
	# exists while configuring a project - a script run with cmake -P (the test of this function) has no build to
	# re-run - so it is left out there
	set(_ce_glob_options LIST_DIRECTORIES false RELATIVE "${dir}")
	if (NOT CMAKE_SCRIPT_MODE_FILE)
		list(APPEND _ce_glob_options CONFIGURE_DEPENDS)
	endif ()

	file(GLOB_RECURSE _ce_content_files ${_ce_glob_options} "${dir}/*")

	set(_ce_kept "")

	foreach (_ce_file IN LISTS _ce_content_files)
		if (NOT _ce_file MATCHES "(^|/)\\.")
			list(APPEND _ce_kept "${_ce_file}")
		endif ()
	endforeach ()

	list(SORT _ce_kept)
	set(${out_var} "${_ce_kept}" PARENT_SCOPE)
endfunction ()

# ce_read_texture_settings(<settings_file> <bake_var> <color_space_var>)
#
# Reads the settings of one image of an application's content: the <image>.texture.json file next to it, a JSON object
# with two optional members. "bake" (true or false, default true): whether CE_TextureCompiler turns the image into a
# KTX 2.0 texture, or the image is shipped as it is - for one the application decodes itself. "colorSpace" ("srgb" or
# "linear", default "srgb"): color, averaged in linear light, or data such as a normal map, averaged as plain numbers.
# No file means the defaults. Anything else - not a JSON object, an unknown member, a value of the wrong type - stops
# the configure step: a misspelt "colourSpace" that was ignored would bake a normal map as color, and nothing would say so
function (ce_read_texture_settings settings_file bake_var color_space_var)
	set(_ce_bake ON)
	set(_ce_color_space "srgb")

	if (EXISTS "${settings_file}")
		file(READ "${settings_file}" _ce_json)

		# ERROR_VARIABLE turns a parse error into a value instead of stopping here, so the message can name the file.
		# On success it holds NOTFOUND, which if() reads as false
		string(JSON _ce_type ERROR_VARIABLE _ce_error TYPE "${_ce_json}")
		if (_ce_error OR NOT _ce_type STREQUAL "OBJECT")
			message(FATAL_ERROR "${settings_file}: expected a JSON object:\n${_ce_error}")
		endif ()

		# A while rather than foreach(RANGE): RANGE counts up to its bound included, so an empty object {} would need a
		# case of its own
		string(JSON _ce_member_count LENGTH "${_ce_json}")
		set(_ce_index 0)
		while (_ce_index LESS _ce_member_count)
			string(JSON _ce_key MEMBER "${_ce_json}" ${_ce_index})
			string(JSON _ce_value_type TYPE "${_ce_json}" "${_ce_key}")
			string(JSON _ce_value GET "${_ce_json}" "${_ce_key}")

			if (_ce_key STREQUAL "bake")
				# A JSON boolean comes back as ON or OFF, which if() reads as one
				if (NOT _ce_value_type STREQUAL "BOOLEAN")
					message(FATAL_ERROR "${settings_file}: \"bake\" must be true or false")
				endif ()

				set(_ce_bake "${_ce_value}")

			elseif (_ce_key STREQUAL "colorSpace")
				if (NOT _ce_value_type STREQUAL "STRING" OR NOT _ce_value MATCHES "^(srgb|linear)$")
					message(FATAL_ERROR "${settings_file}: \"colorSpace\" must be \"srgb\" or \"linear\"")
				endif ()

				set(_ce_color_space "${_ce_value}")

			else ()
				message(FATAL_ERROR "${settings_file}: unknown setting \"${_ce_key}\" (known: bake, colorSpace)")
			endif ()

			math(EXPR _ce_index "${_ce_index} + 1")
		endwhile ()
	endif ()

	set(${bake_var} "${_ce_bake}" PARENT_SCOPE)
	set(${color_space_var} "${_ce_color_space}" PARENT_SCOPE)
endfunction ()

# ce_sort_application_content(<dir> <files_var> <textures_var> <color_spaces_var> [TEXTURE_FORMATS <format>...])
#
# Sorts an application's content folder into what is shipped as it is and what is baked first, as paths relative to
# <dir>, in ce_collect_application_content's order. Every image CE_TextureCompiler decodes (PNG, JPEG, TGA, BMP, in any
# case) goes to <textures_var>, unless its <image>.texture.json says "bake": false; <color_spaces_var> holds each
# texture's color space, at the same index. Everything else, the images left alone included, goes to <files_var>. The
# .texture.json files are read, never shipped, and one whose image is missing stops the configure step. TEXTURE_FORMATS
# are the GPU-ready copies each texture gets as well (ce_get_baked_texture_name), checked against the other names. A
# function of its own so the rules can be tested without configuring an application (Engine/Tests/CMake/Applications)
function (ce_sort_application_content dir files_var textures_var color_spaces_var)
	cmake_parse_arguments(PARSE_ARGV 4 _ce_arg "" "" "TEXTURE_FORMATS")

	ce_collect_application_content("${dir}" _ce_all_files)

	set(_ce_files "")
	set(_ce_textures "")
	set(_ce_color_spaces "")

	foreach (_ce_file IN LISTS _ce_all_files)
		string(TOLOWER "${_ce_file}" _ce_lower_file)

		if (_ce_file MATCHES "\\.texture\\.json$")
			# Settings left behind by a renamed or deleted image would silently apply to nothing: their image must be in
			# the folder, and be one that can be baked
			string(REGEX REPLACE "\\.texture\\.json$" "" _ce_image "${_ce_file}")
			string(TOLOWER "${_ce_image}" _ce_lower_image)
			list(FIND _ce_all_files "${_ce_image}" _ce_image_index)
			if (_ce_image_index EQUAL -1 OR NOT _ce_lower_image MATCHES "\\.(png|jpe?g|tga|bmp)$")
				message(FATAL_ERROR "CONTENT: '${_ce_file}' holds the settings of '${_ce_image}', which is not an image of ${dir}")
			endif ()

			# Read while configuring, so an edit has to configure again: CONFIGURE_DEPENDS only notices files added or
			# removed, not a changed one
			set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${dir}/${_ce_file}")

		elseif (_ce_lower_file MATCHES "\\.(png|jpe?g|tga|bmp)$")
			ce_read_texture_settings("${dir}/${_ce_file}.texture.json" _ce_bake _ce_color_space)
			if (_ce_bake)
				list(APPEND _ce_textures "${_ce_file}")
				list(APPEND _ce_color_spaces "${_ce_color_space}")
			else ()
				list(APPEND _ce_files "${_ce_file}")
			endif ()
		else ()
			list(APPEND _ce_files "${_ce_file}")
		endif ()
	endforeach ()

	# Two files shipped at one path: Logo.png and Logo.jpg both bake into Logo.ktx2, and a Logo.ktx2 the folder already
	# holds is shipped there too. The build would write one file twice, and which one ends up in the bundle would depend
	# on the order the commands run. Compared without case: the macOS and Windows file systems take Logo.ktx2 and
	# logo.ktx2 for the same file
	set(_ce_shipped "")
	set(_ce_shipped_from "")
	foreach (_ce_file IN LISTS _ce_files)
		string(TOLOWER "${_ce_file}" _ce_lower_file)
		list(APPEND _ce_shipped "${_ce_lower_file}")
		list(APPEND _ce_shipped_from "${_ce_file}")
	endforeach ()

	# Every texture ships as its UASTC file, and once more per GPU-ready format: "" stands for the UASTC one
	foreach (_ce_texture IN LISTS _ce_textures)
		foreach (_ce_format IN ITEMS "" ${_ce_arg_TEXTURE_FORMATS})
			if (_ce_format)
				ce_get_baked_texture_name("${_ce_texture}" _ce_baked_name FORMAT ${_ce_format})
			else ()
				ce_get_baked_texture_name("${_ce_texture}" _ce_baked_name)
			endif ()
			string(TOLOWER "${_ce_baked_name}" _ce_lower_baked_name)

			list(FIND _ce_shipped "${_ce_lower_baked_name}" _ce_clash_index)
			if (NOT _ce_clash_index EQUAL -1)
				list(GET _ce_shipped_from ${_ce_clash_index} _ce_other)
				message(FATAL_ERROR "CONTENT: '${_ce_texture}' and '${_ce_other}' would both be shipped as '${_ce_baked_name}'")
			endif ()

			list(APPEND _ce_shipped "${_ce_lower_baked_name}")
			list(APPEND _ce_shipped_from "${_ce_texture}")
		endforeach ()
	endforeach ()

	set(${files_var} "${_ce_files}" PARENT_SCOPE)
	set(${textures_var} "${_ce_textures}" PARENT_SCOPE)
	set(${color_spaces_var} "${_ce_color_spaces}" PARENT_SCOPE)
endfunction ()

# ce_get_baked_texture_name(<image> <out_var>)
#
# The path an image of the content is shipped at once baked: the same path with the extension changed, "Models/Rock/
# Albedo.png" -> "Models/Rock/Albedo.ktx2"; with FORMAT, the GPU-ready copy in that format, "Models/Rock/Albedo.astc.ktx2".
# The one place the rule is written in CMake: the collision check and the bake commands both need it, and two copies
# of it could drift apart. Core::BakedTexture::GetGpuReadyPath writes the same rule for the loader
function (ce_get_baked_texture_name image out_var)
	cmake_parse_arguments(PARSE_ARGV 2 _ce_arg "" "FORMAT" "")

	set(_ce_suffix ".ktx2")
	if (_ce_arg_FORMAT)
		set(_ce_suffix ".${_ce_arg_FORMAT}.ktx2")
	endif ()
	string(REGEX REPLACE "\\.[^./]+$" "${_ce_suffix}" _ce_baked_name "${image}")

	set(${out_var} "${_ce_baked_name}" PARENT_SCOPE)
endfunction ()

function (ce_configure_application target)
	cmake_parse_arguments(PARSE_ARGV 1 ARG
		"NO_ENTRY_POINT"
		"OUTPUT_NAME;BUNDLE_NAME;BUNDLE_ID;ASSET_CATALOG;INFO_PLIST;ENTITLEMENTS;CONTENT"
		"TEXTURE_FORMATS"
	)

	if (ARG_UNPARSED_ARGUMENTS)
		message(FATAL_ERROR "ce_configure_application(${target}): unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
	endif ()

	if (NOT TARGET ${target})
		message(FATAL_ERROR "ce_configure_application(${target}): no such target - create it first with add_executable()")
	endif ()

	# The names CE_TextureCompiler's --encoding takes for a GPU-ready file; uastc and raw are not GPU-ready copies
	foreach (_ce_format IN LISTS ARG_TEXTURE_FORMATS)
		if (NOT _ce_format MATCHES "^(astc|bc7)$")
			message(FATAL_ERROR "ce_configure_application(${target}): TEXTURE_FORMATS '${_ce_format}' is not one (known: astc, bc7)")
		endif ()
	endforeach ()

	get_target_property(_ce_target_type ${target} TYPE)
	if (NOT _ce_target_type STREQUAL "EXECUTABLE")
		message(FATAL_ERROR "ce_configure_application(${target}): is a ${_ce_target_type}, expected an add_executable() target")
	endif ()
	# Source file properties (MACOSX_PACKAGE_LOCATION on the shaders, below) are scoped to a directory: they are set in
	# the calling directory, so the target has to live there too or the bundle silently loses its shaders
	get_target_property(_ce_target_dir ${target} SOURCE_DIR)
	if (NOT _ce_target_dir STREQUAL CMAKE_CURRENT_SOURCE_DIR)
		message(FATAL_ERROR "ce_configure_application(${target}): call it from the CMakeLists.txt that creates the target (${_ce_target_dir})")
	endif ()

	# The name of the produced binary (Contents/MacOS/<name> inside the bundle). Kept in ONE place because Info.plist's
	# CFBundleExecutable has to match it exactly: when it does not, Launch Services cannot find the executable the plist
	# advertises and Finder refuses to open the app with "you can't open the application because it may be damaged or
	# incomplete" - even though the bundle is correctly signed and running Contents/MacOS/<name> from a terminal works
	if (NOT ARG_OUTPUT_NAME)
		set(ARG_OUTPUT_NAME "${target}")
	endif ()
	if (NOT ARG_BUNDLE_NAME)
		set(ARG_BUNDLE_NAME "${ARG_OUTPUT_NAME}")
	endif ()
	if (NOT ARG_BUNDLE_ID)
		string(TOLOWER "${ARG_OUTPUT_NAME}" _ce_lower_name)
		string(REGEX REPLACE "[^a-z0-9.-]" "-" _ce_lower_name "${_ce_lower_name}")
		set(ARG_BUNDLE_ID "com.celestialengine.${_ce_lower_name}")
	endif ()
	if (NOT ARG_INFO_PLIST)
		set(ARG_INFO_PLIST "${CE_APPLICATION_TEMPLATES_DIR}/Info.plist.in")
	endif ()
	if (NOT ARG_ENTITLEMENTS)
		set(ARG_ENTITLEMENTS "${CE_APPLICATION_TEMPLATES_DIR}/Entitlements.plist")
	endif ()

	foreach (_ce_path_arg IN ITEMS ASSET_CATALOG INFO_PLIST ENTITLEMENTS CONTENT)
		if (ARG_${_ce_path_arg})
			get_filename_component(ARG_${_ce_path_arg} "${ARG_${_ce_path_arg}}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
		endif ()
	endforeach ()

	# The application's content, sorted now while the relative paths are known: the files shipped as they are, installed
	# below with the shaders, and the images baked first
	set(_ce_content_files "")
	set(_ce_texture_files "")
	set(_ce_texture_color_spaces "")
	if (ARG_CONTENT)
		if (NOT IS_DIRECTORY "${ARG_CONTENT}")
			message(FATAL_ERROR "ce_configure_application(${target}): CONTENT '${ARG_CONTENT}' is not a directory")
		endif ()
		ce_sort_application_content("${ARG_CONTENT}" _ce_content_files _ce_texture_files _ce_texture_color_spaces
			TEXTURE_FORMATS ${ARG_TEXTURE_FORMATS}
		)
	endif ()

	# The images: one CE_TextureCompiler run each, into a folder of this directory's build tree laid out like the
	# content. The baked files are sources of the target - which makes the target the one owner of their commands, as
	# Xcode wants - and are shipped at their image's path with the extension changed: "UI/Logo.png" -> "UI/Logo.ktx2"
	set(_ce_baked_dir "${CMAKE_CURRENT_BINARY_DIR}/${target}BakedContent")
	set(_ce_baked_textures "")

	foreach (_ce_texture _ce_color_space IN ZIP_LISTS _ce_texture_files _ce_texture_color_spaces)
		ce_get_baked_texture_name("${_ce_texture}" _ce_baked_name)
		set(_ce_baked "${_ce_baked_dir}/${_ce_baked_name}")

		# The settings file is a dependency as well as being read while configuring: Ninja re-runs a command whose line
		# changed (a new --color-space), but Makefiles compare only file dates
		set(_ce_texture_depends "${ARG_CONTENT}/${_ce_texture}")
		if (EXISTS "${ARG_CONTENT}/${_ce_texture}.texture.json")
			list(APPEND _ce_texture_depends "${ARG_CONTENT}/${_ce_texture}.texture.json")
		endif ()

		# The target's name, not a path: CMake runs the configuration being built and waits for it. Depending on it
		# re-bakes every texture when the compiler changes, as the shaders are recompiled with theirs
		add_custom_command(
			OUTPUT "${_ce_baked}"
			COMMAND CE_TextureCompiler --input "${ARG_CONTENT}/${_ce_texture}" --output "${_ce_baked}" --color-space ${_ce_color_space}
			DEPENDS ${_ce_texture_depends} CE_TextureCompiler
			COMMENT "Baking ${_ce_texture} (${_ce_color_space})"
			VERBATIM
		)

		list(APPEND _ce_baked_textures "${_ce_baked}")

		# One more run per GPU-ready format, from the image rather than from the UASTC file: the commands stay
		# independent, so the build runs them side by side
		foreach (_ce_format IN LISTS ARG_TEXTURE_FORMATS)
			ce_get_baked_texture_name("${_ce_texture}" _ce_ready_name FORMAT ${_ce_format})
			set(_ce_ready "${_ce_baked_dir}/${_ce_ready_name}")

			add_custom_command(
				OUTPUT "${_ce_ready}"
				COMMAND CE_TextureCompiler --input "${ARG_CONTENT}/${_ce_texture}" --output "${_ce_ready}" --color-space ${_ce_color_space} --encoding ${_ce_format}
				DEPENDS ${_ce_texture_depends} CE_TextureCompiler
				COMMENT "Baking ${_ce_texture} (${_ce_color_space}, ${_ce_format})"
				VERBATIM
			)

			list(APPEND _ce_baked_textures "${_ce_ready}")
		endforeach ()
	endforeach ()

	if (_ce_baked_textures)
		target_sources(${target} PRIVATE
			${_ce_baked_textures}
		)
	endif ()

	# The shaders of every compiled-in graphics backend (CE_RENDER_BACKENDS), and the targets that produce them. Selected
	# by the CE_RENDER_* switches rather than by whether the variables are set: those are cache variables, and a
	# re-configure that drops a backend would otherwise still find the previous selection's value in them
	set(_ce_shader_resources "")
	set(_ce_shader_targets "")

	if (CE_RENDER_METAL)
		# Shaders are listed as bundle resources instead of being copied in POST_BUILD steps: that way they are real
		# build dependencies of the application, so editing a shader re-copies it into the bundle without a relink
		set_source_files_properties(${CE_METAL_SHADERS_LIB_PATH} PROPERTIES
			GENERATED TRUE
			MACOSX_PACKAGE_LOCATION "Resources/Engine/Shaders/Metal"
		)

		list(APPEND _ce_shader_resources ${CE_METAL_SHADERS_LIB_PATH})
		list(APPEND _ce_shader_targets CE_MetalShaders)
	endif ()

	if (CE_RENDER_OPENGL)
		# GLSL is compiled by the driver at run time, so the .glsl files CE_ShaderCompiler generated are bundled as they
		# are. GENERATED, like the Metal library: they do not exist until the build has run the shader compiler
		if (APPLE)
			set_source_files_properties(${CE_OPENGL_SHADERS_SOURCES} PROPERTIES
				GENERATED TRUE
				MACOSX_PACKAGE_LOCATION "Resources/Engine/Shaders/OpenGL"
			)
		endif ()

		list(APPEND _ce_shader_resources ${CE_OPENGL_SHADERS_SOURCES})
		list(APPEND _ce_shader_targets CE_OpenGLShaders)
	endif ()

	# On macOS the executable becomes a bundle, and the shaders become its resources (MACOSX_PACKAGE_LOCATION above).
	# MACOSX_BUNDLE is a target property, so setting it after add_executable() is the same as passing it there
	if (APPLE)
		set_target_properties(${target} PROPERTIES
			MACOSX_BUNDLE TRUE
		)

		target_sources(${target} PRIVATE
			${_ce_shader_resources}
		)

		# Each content file becomes a bundle resource at its own subfolder of Resources/Content. HEADER_FILE_ONLY so a
		# .c or .metal among them is shipped as data, never compiled as one of the application's sources
		foreach (_ce_file IN LISTS _ce_content_files)
			get_filename_component(_ce_subdir "${_ce_file}" DIRECTORY)
			set(_ce_location "Resources/Content")
			if (_ce_subdir)
				string(APPEND _ce_location "/${_ce_subdir}")
			endif ()

			set_source_files_properties("${ARG_CONTENT}/${_ce_file}" PROPERTIES
				MACOSX_PACKAGE_LOCATION "${_ce_location}"
				HEADER_FILE_ONLY TRUE
			)
			target_sources(${target} PRIVATE
				"${ARG_CONTENT}/${_ce_file}"
			)
		endforeach ()

		# The baked textures the same way, at the subfolder of Resources/Content their image sits in: none for an image
		# at the top of the content, which needs the same care as the files above
		foreach (_ce_baked IN LISTS _ce_baked_textures)
			file(RELATIVE_PATH _ce_baked_relative "${_ce_baked_dir}" "${_ce_baked}")
			get_filename_component(_ce_subdir "${_ce_baked_relative}" DIRECTORY)
			set(_ce_location "Resources/Content")
			if (_ce_subdir)
				string(APPEND _ce_location "/${_ce_subdir}")
			endif ()

			set_source_files_properties("${_ce_baked}" PROPERTIES
				MACOSX_PACKAGE_LOCATION "${_ce_location}"
				HEADER_FILE_ONLY TRUE
			)
		endforeach ()
	endif ()

	add_dependencies(${target} ${_ce_shader_targets})

	# Treating the shaders as link dependencies forces the application to relink when they change, which is what
	# re-runs the POST_BUILD steps below (code signing, the non-Apple copy into Resources/). Without it the freshly
	# built shaders would land in the bundle while the ad-hoc signature still sealed the previous ones
	set_property(TARGET ${target} APPEND PROPERTY
		LINK_DEPENDS ${_ce_shader_resources}
	)

	# And for the textures: a re-baked texture has to be sealed too
	if (_ce_baked_textures)
		set_property(TARGET ${target} APPEND PROPERTY
			LINK_DEPENDS ${_ce_baked_textures}
		)
	endif ()

	# Same for the content: an edited file must reach the bundle and be sealed by a new signature
	foreach (_ce_file IN LISTS _ce_content_files)
		set_property(TARGET ${target} APPEND PROPERTY
			LINK_DEPENDS "${ARG_CONTENT}/${_ce_file}"
		)
	endforeach ()

	if (NOT APPLE)
		# A plain executable has no bundle to carry its resources, so they are copied next to it, mirroring the macOS
		# bundle's Resources/Shaders/<API> layout (see the platform-specific relative path chosen in FileSystem)
		add_custom_command(TARGET ${target} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${target}>/Resources/Engine/Shaders"
			COMMENT "Creating Resources/Shaders"
		)

		if (CE_RENDER_OPENGL)
			add_custom_command(TARGET ${target} POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${target}>/Resources/Engine/Shaders/OpenGL"
				COMMENT "Creating Resources/Shaders/OpenGL"
			)

			foreach (_ce_shader_file ${CE_OPENGL_SHADERS_SOURCES})
				add_custom_command(TARGET ${target} POST_BUILD
					COMMAND ${CMAKE_COMMAND} -E copy_if_different
					"${_ce_shader_file}"
					"$<TARGET_FILE_DIR:${target}>/Resources/Engine/Shaders/OpenGL/"
					COMMENT "Copying ${_ce_shader_file} to Resources/Engine/Shaders/OpenGL"
				)
			endforeach ()
		endif ()

		# The content mirrors the bundle's Resources/Content, subfolders included
		foreach (_ce_file IN LISTS _ce_content_files)
			add_custom_command(TARGET ${target} POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
				"${ARG_CONTENT}/${_ce_file}"
				"$<TARGET_FILE_DIR:${target}>/Resources/Content/${_ce_file}"
				COMMENT "Copying ${_ce_file} to Resources/Content"
			)
		endforeach ()

		# So do the baked textures, at their image's path
		foreach (_ce_baked IN LISTS _ce_baked_textures)
			file(RELATIVE_PATH _ce_baked_relative "${_ce_baked_dir}" "${_ce_baked}")
			add_custom_command(TARGET ${target} POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
				"${_ce_baked}"
				"$<TARGET_FILE_DIR:${target}>/Resources/Content/${_ce_baked_relative}"
				COMMENT "Copying ${_ce_baked_relative} to Resources/Content"
			)
		endforeach ()
	endif ()

	set_target_properties(${target} PROPERTIES
		LINKER_LANGUAGE CXX
		OUTPUT_NAME "${ARG_OUTPUT_NAME}"
	)

	# The application's name as the file system needs it: the folder its user data goes in (config://). PRIVATE, so it
	# reaches the executable's own sources - EntryPoint.cpp among them - and never the engine libraries, which serve
	# every application at once. It ends up as a folder name, so it must stay one path segment
	if (ARG_OUTPUT_NAME MATCHES "[/\\:]")
		message(FATAL_ERROR "ce_configure_application(${target}): OUTPUT_NAME '${ARG_OUTPUT_NAME}' cannot contain '/', '\\' or ':'")
	endif ()

	# The display name (BUNDLE_NAME, what Finder and the menu bar show) is also the window's title: EntryPoint.cpp
	# hands it to InitFromCommandLine. A '"' or '\' would end or escape the string literal it becomes
	if (ARG_BUNDLE_NAME MATCHES "[\"\\\\]")
		message(FATAL_ERROR "ce_configure_application(${target}): BUNDLE_NAME '${ARG_BUNDLE_NAME}' cannot contain '\"' or '\\'")
	endif ()

	target_compile_definitions(${target} PRIVATE
		CE_APPLICATION_NAME="${ARG_OUTPUT_NAME}"
		CE_APPLICATION_DISPLAY_NAME="${ARG_BUNDLE_NAME}"
	)

	# main() belongs in the executable - macOS takes the entry point from the main binary only, never from a dylib - so
	# it is compiled here, as one of the application's own sources, and not into an engine library. That also hands it
	# this application's CE_APPLICATION_NAME, which a library compiled once for every application could not have
	if (NOT ARG_NO_ENTRY_POINT)
		target_sources(${target} PRIVATE
			"${CE_ENGINE_ROOT_DIR}/Source/Launch/src/source/CelestialEngine/EntryPoint.cpp"
		)
	endif ()

	# Windows: delay-load the module DLLs and register DLL/ as their search directory
	ce_enable_dll_bootstrap(${target})

	if (APPLE)
		# macOS ships the application as a self-contained .app bundle: every module .dylib is embedded into
		# Contents/Frameworks/ instead of pointing at an external DLL/ folder, so the bundle stays portable
		ce_bundle_apple_frameworks(${target})
	else ()
		# Linux: embed an $ORIGIN-relative RPATH pointing at DLL/
		ce_set_dll_search_rpath(${target} "DLL")
	endif ()

	if (APPLE)
		# Values the Info.plist template reads (@CE_APP_...@ / @PROJECT_VERSION@ - PROJECT_VERSION is the calling
		# project's - and @CMAKE_OSX_DEPLOYMENT_TARGET@, the minimum macOS of the top-level CMakeLists.txt). Configured once, into the build tree, and THAT is the bundle's Info.plist source everywhere below
		set(CE_APP_OUTPUT_NAME "${ARG_OUTPUT_NAME}")
		set(CE_APP_BUNDLE_NAME "${ARG_BUNDLE_NAME}")
		set(CE_APP_BUNDLE_ID "${ARG_BUNDLE_ID}")

		# Two of them, because the Metal tooling keys are gated per configuration and configure_file runs ONCE for all
		# three under a multi-config generator - it cannot see $<CONFIG>. Writing the genex into the plist instead is
		# not an option either: a generator expression ends at the first '>', which every XML tag in the fragment
		# contains. So the variant is chosen at build time, by the POST_BUILD copy below, out of two files configured here.
		#
		# The plain one first: it is the bundle's default (MACOSX_BUNDLE_INFO_PLIST below), so a build that never reached
		# the copy ships without the keys rather than with them
		set(CE_APP_METAL_TOOLING_KEYS "	<!-- Metal HUD and GPU capture: not in this configuration, see CE_METAL_TOOLING_CONFIGS. -->")

		set(_ce_info_plist "${CMAKE_CURRENT_BINARY_DIR}/${target}.Info.plist")
		configure_file("${ARG_INFO_PLIST}" "${_ce_info_plist}" @ONLY)

		ce_get_metal_tooling_keys(CE_APP_METAL_TOOLING_KEYS)

		set(_ce_info_plist_tooling "${CMAKE_CURRENT_BINARY_DIR}/${target}.Info.MetalTooling.plist")
		configure_file("${ARG_INFO_PLIST}" "${_ce_info_plist_tooling}" @ONLY)

		ce_get_metal_tooling_condition(_ce_metal_tooling)

		set_target_properties(${target} PROPERTIES
			MACOSX_BUNDLE_BUNDLE_NAME "${ARG_BUNDLE_NAME}"
			MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
			MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
			MACOSX_BUNDLE_EXECUTABLE_NAME "${ARG_OUTPUT_NAME}"
			MACOSX_BUNDLE_GUI_IDENTIFIER "${ARG_BUNDLE_ID}"
			MACOSX_BUNDLE_INFO_PLIST "${_ce_info_plist}"
			# The Xcode generator's own copy of the identifier: Xcode checks the plist's CFBundleIdentifier against it
			# (and signs with it), and warns on every build while it is empty. Ignored by the Ninja generators
			XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${ARG_BUNDLE_ID}"
		)

		# CMake also writes the bundle's Info.plist itself, from MACOSX_BUNDLE_INFO_PLIST, at every generate step whose
		# result differs from the file there - the regeneration a build starts after an edited CMakeLists.txt or a new
		# file in a globbed folder. Nothing relinks then, so the POST_BUILD copy below does not run, and the bundle is
		# left with the plain plist (the keys gone in Debug) and a broken signature ("invalid Info.plist"). A file
		# touched at every configure, which the link depends on, makes the next build relink and put the right one back
		set(_ce_generated_stamp "${CMAKE_CURRENT_BINARY_DIR}/${target}.Generated.stamp")
		file(TOUCH "${_ce_generated_stamp}")

		# Same reasoning as the shaders above: the plists are only ever installed by a POST_BUILD step, and POST_BUILD
		# steps run only when the target relinks. Without this, editing the template reconfigured and rewrote the file
		# in the build tree but left the .app holding the previous one until something unrelated forced a relink
		set_property(TARGET ${target} APPEND PROPERTY
			LINK_DEPENDS "${_ce_info_plist}" "${_ce_info_plist_tooling}" "${_ce_generated_stamp}"
		)

		# Copies the CONFIGURED plist, not the raw template: copying the template verbatim would overwrite the
		# generated one with a file still full of @PLACEHOLDERS@.
		#
		# This is also where the per-configuration choice is made. MACOSX_BUNDLE_INFO_PLIST above takes no generator
		# expression - it is consumed when the bundle skeleton is generated, before any configuration is picked - so the
		# skeleton always gets the plain plist and this step, which runs before the signing step below, puts the right
		# one in place. Changing CE_METAL_TOOLING_CONFIGS changes this command, and so relinks the target
		add_custom_command(TARGET ${target} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different
			"$<IF:${_ce_metal_tooling},${_ce_info_plist_tooling},${_ce_info_plist}>"
			"$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Info.plist"
			COMMENT "Copying Info.plist to the ${target} bundle"
		)

		if (ARG_ASSET_CATALOG)
			add_custom_command(TARGET ${target} POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Resources"
				COMMAND xcrun actool "${ARG_ASSET_CATALOG}"
				--compile "$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Resources"
				--platform macosx
				--minimum-deployment-target "${CMAKE_OSX_DEPLOYMENT_TARGET}"
				--app-icon AppIcon
				--output-partial-info-plist "${CMAKE_CURRENT_BINARY_DIR}/${target}.AppIcon-Info.plist"
				COMMENT "Compiling the ${target} asset catalog"
			)
		endif ()

		# Running the app leaves ImGui's imgui.ini next to the executable (its CWD is Contents/MacOS). A non-executable
		# file in the bundle root makes the next codesign fail ("unsealed contents present in the bundle root"), so the
		# leftovers are swept before signing - it is user state, nothing that belongs in a signed bundle. Registered
		# before the signing step on purpose
		add_custom_command(TARGET ${target} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E rm -f
			"$<TARGET_BUNDLE_CONTENT_DIR:${target}>/MacOS/imgui.ini"
			"$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Resources/imgui.ini"
			COMMENT "Removing stray imgui.ini from the ${target} bundle"
			VERBATIM
		)

		# Ad-hoc signature with the entitlements. Deliberately NOT --deep: it resigns nested content (Contents/Frameworks)
		# in an unspecified order and does not reliably produce a valid seal - Apple's own codesign docs call it
		# deprecated for exactly this reason. The embedded module libraries are already signed individually as they are
		# copied in (see ce_bundle_apple_frameworks, registered - and so run - before this step), so a plain, non-deep
		# sign here only needs to seal the outer bundle around already-valid nested code
		add_custom_command(TARGET ${target} POST_BUILD
			COMMAND codesign --force --sign -
			--entitlements "${ARG_ENTITLEMENTS}"
			"$<TARGET_BUNDLE_DIR:${target}>"
			COMMENT "Code signing ${target} with entitlements"
		)
	endif ()

	target_link_libraries(${target} PRIVATE
		CE_Config
		CE_Engine
	)
endfunction ()
