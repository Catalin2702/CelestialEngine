#
# Module: CelestialEngine/Engine/Tests/CMake/Applications
# File: ApplicationMetalToolingTests.cmake
# Created by: Catalin Chirosca
# Created: 2026-12-20
# Updated by: Catalin Chirosca
# Updated: 2026-12-20
#

# Which configurations get the Metal tooling keys in their Info.plist (Engine/CMake/CEApplication.cmake), run as a
# script: ce_get_metal_tooling_condition on the lists CE_METAL_TOOLING_CONFIGS may hold, the fragment
# ce_get_metal_tooling_keys gives, and the default Info.plist template configured with and without it. A failed check stops with FATAL_ERROR, which fails the test.
#
# A refused list also stops with FATAL_ERROR, which would end this script with it: those cases run this same file again
# in a process of its own (RUN_CONFIGS set), and check its exit code and its message

include("${CE_ENGINE_CMAKE_DIR}/CEApplication.cmake")
include("${SUPPORT_DIR}/Expect.cmake")

# The second process: one call, which is expected to stop the script
if (DEFINED RUN_CONFIGS)
	set(CE_METAL_TOOLING_CONFIGS "${RUN_CONFIGS}")
	# A list cannot cross the command line whole: RUN_KNOWN comes with ',' between the names
	if (DEFINED RUN_KNOWN)
		string(REPLACE "," ";" CMAKE_CONFIGURATION_TYPES "${RUN_KNOWN}")
	endif ()
	ce_get_metal_tooling_condition(condition)
	return()
endif ()

# Runs one refused list in a process of its own: it must fail, with a message matching <regex>. CMake wraps the text of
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

# The condition CE_METAL_TOOLING_CONFIGS = <configs> gives, in a build whose configurations are the default ones
function(expect_condition configs expected what)
	set(CE_METAL_TOOLING_CONFIGS "${configs}")
	ce_get_metal_tooling_condition(condition)
	expect_equal("${condition}" "${expected}" "ce_get_metal_tooling_condition: ${what}")
endfunction()

# ============================================================================
# ce_get_metal_tooling_condition
# ============================================================================

# The default of the cache variable: Debug alone, so Release measures like what ships
ce_get_metal_tooling_condition(condition)
expect_equal("${condition}" "$<CONFIG:Debug>" "ce_get_metal_tooling_condition: the default must be Debug only")

# A list, with ';' or ',' between the names: one $<CONFIG:...> with commas, the form the generator expression takes
expect_condition("Debug;Release" "$<CONFIG:Debug,Release>" "a ';' list")
expect_condition("Debug,Release" "$<CONFIG:Debug,Release>" "a ',' list")

# Names compared without case, as $<CONFIG> does, and written back as the build spells them; spaces around them ignored
expect_condition("release, DIST" "$<CONFIG:Release,Dist>" "case and spaces")

# A name given twice counts once
expect_condition("Debug;debug;DEBUG" "$<CONFIG:Debug>" "duplicates")

# Empty, or nothing but separators: no configuration gets the keys, and the condition is a plain 0
expect_condition("" "0" "an empty list")
expect_condition(";" "0" "only ';'")
expect_condition(" , " "0" "only ',' and spaces")

# Every configuration
expect_condition("Debug;Release;Dist" "$<CONFIG:Debug,Release,Dist>" "every configuration")

# The configurations are the build's, not a fixed list: a build with a Profile configuration accepts it
block()
	set(CMAKE_CONFIGURATION_TYPES Debug Profile)
	expect_condition("profile" "$<CONFIG:Profile>" "a configuration of the build's own")
endblock()

# Refused, naming the bad entry and what the build has
expect_refused("a misspelt configuration"
	"CE_METAL_TOOLING_CONFIGS: 'Relase' is not a configuration of this build \\(known: Debug, Release, Dist\\)"
	"-DRUN_CONFIGS=Debug,Relase")
expect_refused("a configuration this build does not have"
	"CE_METAL_TOOLING_CONFIGS: 'Dist' is not a configuration of this build \\(known: Debug, Profile\\)"
	"-DRUN_CONFIGS=Dist" "-DRUN_KNOWN=Debug,Profile")
expect_refused("a value meant for a BOOL option"
	"CE_METAL_TOOLING_CONFIGS: 'ON' is not a configuration of this build"
	"-DRUN_CONFIGS=ON")

# ============================================================================
# ce_get_metal_tooling_keys
# ============================================================================

# Both keys, each followed by its value, every line indented with one tab as the template's own keys are, and no line
# break after the last one: the template's own line follows the placeholder, so one more would leave an empty line
ce_get_metal_tooling_keys(keys)
expect_equal("${keys}" "\t<key>MetalHudEnabled</key>\n\t<true/>\n\t<key>MetalCaptureEnabled</key>\n\t<true/>"
	"ce_get_metal_tooling_keys: wrong fragment")

# ============================================================================
# The default Info.plist template, with and without the keys
# ============================================================================

# The values ce_configure_application sets before configuring the template
set(CE_APP_OUTPUT_NAME "ToolingTest")
set(CE_APP_BUNDLE_NAME "Tooling Test")
set(CE_APP_BUNDLE_ID "com.celestialengine.toolingtest")
set(PROJECT_VERSION "1.2.3")
set(CMAKE_OSX_DEPLOYMENT_TARGET "27.0")

set(plistDir "${WORK_DIR}/MetalTooling")
file(MAKE_DIRECTORY "${plistDir}")

# Without the keys: a comment in their place, nothing Metal reads
set(CE_APP_METAL_TOOLING_KEYS "	<!-- Metal HUD and GPU capture: not in this configuration, see CE_METAL_TOOLING_CONFIGS. -->")
configure_file("${CE_APPLICATION_TEMPLATES_DIR}/Info.plist.in" "${plistDir}/Plain.plist" @ONLY)
file(READ "${plistDir}/Plain.plist" plain)
if (plain MATCHES "<key>Metal(Hud|Capture)Enabled</key>")
	message(FATAL_ERROR "Info.plist.in: the plain variant must not carry the Metal tooling keys")
endif ()

# With them: the fragment ce_configure_application substitutes, so the test reads the text the bundles get
ce_get_metal_tooling_keys(CE_APP_METAL_TOOLING_KEYS)
configure_file("${CE_APPLICATION_TEMPLATES_DIR}/Info.plist.in" "${plistDir}/Tooling.plist" @ONLY)
file(READ "${plistDir}/Tooling.plist" tooling)
expect_match("${tooling}" "<key>MetalHudEnabled</key>[ \t\r\n]*<true/>" "Info.plist.in: the tooling variant must enable the HUD")
expect_match("${tooling}" "<key>MetalCaptureEnabled</key>[ \t\r\n]*<true/>" "Info.plist.in: the tooling variant must enable capture")

# No placeholder left in either
foreach (variant IN ITEMS plain tooling)
	if (${variant} MATCHES "@[A-Z_]+@")
		message(FATAL_ERROR "Info.plist.in: the ${variant} variant still holds a placeholder (${CMAKE_MATCH_0})")
	endif ()
endforeach ()

# Both are property lists macOS can read: an edit that breaks a tag of the template, or a fragment substituted in the
# wrong place, makes the bundle unlaunchable. plutil exists on macOS only; elsewhere this check is skipped
find_program(PLUTIL plutil)
if (PLUTIL)
	foreach (file IN ITEMS Plain.plist Tooling.plist)
		execute_process(COMMAND "${PLUTIL}" -lint "${plistDir}/${file}" RESULT_VARIABLE lintExit OUTPUT_VARIABLE lintOutput ERROR_VARIABLE lintOutput)
		if (NOT lintExit EQUAL 0)
			message(FATAL_ERROR "Info.plist.in: ${file} is not a valid property list\n${lintOutput}")
		endif ()
	endforeach ()
endif ()
