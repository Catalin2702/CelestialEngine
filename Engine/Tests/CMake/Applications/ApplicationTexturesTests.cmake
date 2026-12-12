#
# Module: CelestialEngine/Engine/Tests/CMake/Applications
# File: ApplicationTexturesTests.cmake
# Created by: Catalin Chirosca
# Created: 2026-12-08
# Updated by: Catalin Chirosca
# Updated: 2026-12-12
#

# The rules that decide which images of an application's content are baked (Engine/CMake/CEApplication.cmake), run as a
# script on fake folders: ce_read_texture_settings, ce_get_baked_texture_name, ce_sort_application_content. A failed
# check stops with FATAL_ERROR, which fails the test.
#
# A refusal also stops with FATAL_ERROR, which would end this script with it: those cases run this same file again in a
# process of its own (RUN_SETTINGS / RUN_SORT set), and check its exit code and its message

include("${CE_ENGINE_CMAKE_DIR}/CEApplication.cmake")
include("${SUPPORT_DIR}/Expect.cmake")

# The second process: one call, which is expected to stop the script
if (DEFINED RUN_SETTINGS)
	ce_read_texture_settings("${RUN_SETTINGS}" bake colorSpace)
	return()
endif ()
if (DEFINED RUN_SORT)
	ce_sort_application_content("${RUN_SORT}" files textures colorSpaces TEXTURE_FORMATS ${RUN_SORT_FORMATS})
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

# Writes <dir>/<file>.texture.json with the given JSON text
function(write_settings dir file json)
	file(WRITE "${dir}/${file}.texture.json" "${json}")
endfunction()

# ============================================================================
# ce_read_texture_settings
# ============================================================================

set(settingsDir "${WORK_DIR}/Settings")
file(MAKE_DIRECTORY "${settingsDir}")

# No file: bake, as color
ce_read_texture_settings("${settingsDir}/Missing.png.texture.json" bake colorSpace)
expect_equal("${bake};${colorSpace}" "ON;srgb" "ce_read_texture_settings: no file must give the defaults")

# An empty object: the same defaults
write_settings("${settingsDir}" "Empty.png" "{}")
ce_read_texture_settings("${settingsDir}/Empty.png.texture.json" bake colorSpace)
expect_equal("${bake};${colorSpace}" "ON;srgb" "ce_read_texture_settings: {} must give the defaults")

# Each member on its own leaves the other at its default
write_settings("${settingsDir}" "Cursor.png" "{ \"bake\": false }")
ce_read_texture_settings("${settingsDir}/Cursor.png.texture.json" bake colorSpace)
expect_equal("${bake};${colorSpace}" "OFF;srgb" "ce_read_texture_settings: \"bake\": false")

write_settings("${settingsDir}" "Normal.png" "{\n\t\"colorSpace\": \"linear\"\n}\n")
ce_read_texture_settings("${settingsDir}/Normal.png.texture.json" bake colorSpace)
expect_equal("${bake};${colorSpace}" "ON;linear" "ce_read_texture_settings: \"colorSpace\": \"linear\"")

# Both, in either order
write_settings("${settingsDir}" "Both.png" "{ \"colorSpace\": \"srgb\", \"bake\": true }")
ce_read_texture_settings("${settingsDir}/Both.png.texture.json" bake colorSpace)
expect_equal("${bake};${colorSpace}" "ON;srgb" "ce_read_texture_settings: both members")

# Refused, each with a message naming what is wrong
write_settings("${settingsDir}" "NotJson.png" "{ \"bake\": ")
expect_refused("ce_read_texture_settings: broken JSON" "NotJson\\.png\\.texture\\.json: expected a JSON object"
	"-DRUN_SETTINGS=${settingsDir}/NotJson.png.texture.json")

write_settings("${settingsDir}" "Array.png" "[ \"linear\" ]")
expect_refused("ce_read_texture_settings: an array" "Array\\.png\\.texture\\.json: expected a JSON object"
	"-DRUN_SETTINGS=${settingsDir}/Array.png.texture.json")

write_settings("${settingsDir}" "Misspelled.png" "{ \"colourSpace\": \"linear\" }")
expect_refused("ce_read_texture_settings: an unknown member" "unknown setting \"colourSpace\""
	"-DRUN_SETTINGS=${settingsDir}/Misspelled.png.texture.json")

write_settings("${settingsDir}" "BakeString.png" "{ \"bake\": \"no\" }")
expect_refused("ce_read_texture_settings: bake as a string" "\"bake\" must be true or false"
	"-DRUN_SETTINGS=${settingsDir}/BakeString.png.texture.json")

write_settings("${settingsDir}" "BadSpace.png" "{ \"colorSpace\": \"rgb\" }")
expect_refused("ce_read_texture_settings: an unknown color space" "\"colorSpace\" must be \"srgb\" or \"linear\""
	"-DRUN_SETTINGS=${settingsDir}/BadSpace.png.texture.json")

write_settings("${settingsDir}" "NumberSpace.png" "{ \"colorSpace\": 1 }")
expect_refused("ce_read_texture_settings: a color space that is not a string" "\"colorSpace\" must be \"srgb\" or \"linear\""
	"-DRUN_SETTINGS=${settingsDir}/NumberSpace.png.texture.json")

# ============================================================================
# ce_get_baked_texture_name
# ============================================================================

ce_get_baked_texture_name("Logo.png" name)
expect_equal("${name}" "Logo.ktx2" "ce_get_baked_texture_name: a file at the top")
ce_get_baked_texture_name("Models/Rock/Albedo.JPEG" name)
expect_equal("${name}" "Models/Rock/Albedo.ktx2" "ce_get_baked_texture_name: the folders are kept")
ce_get_baked_texture_name("UI.v2/Icon.png" name)
expect_equal("${name}" "UI.v2/Icon.ktx2" "ce_get_baked_texture_name: a dot in a folder name is not an extension")
ce_get_baked_texture_name("Archive.tar.png" name)
expect_equal("${name}" "Archive.tar.ktx2" "ce_get_baked_texture_name: only the last extension changes")

# The GPU-ready copies: the format before the extension, the rule Core::BakedTexture::GetGpuReadyPath reads them by
ce_get_baked_texture_name("Textures/Logo.png" name FORMAT astc)
expect_equal("${name}" "Textures/Logo.astc.ktx2" "ce_get_baked_texture_name: an ASTC copy")
ce_get_baked_texture_name("UI.v2/Icon.png" name FORMAT bc7)
expect_equal("${name}" "UI.v2/Icon.bc7.ktx2" "ce_get_baked_texture_name: a BC7 copy keeps the folders")

# ============================================================================
# ce_sort_application_content
# ============================================================================

set(content "${WORK_DIR}/Content")

# Shipped as they are: what is not an image the compiler reads, and an image whose settings say "bake": false
file(WRITE "${content}/Welcome.txt" "text")
file(WRITE "${content}/Art/Logo.psd" "not decoded")
file(WRITE "${content}/UI/Cursor.png" "png")
write_settings("${content}/UI" "Cursor.png" "{ \"bake\": false }")

# Baked: every image, in any case and in any folder, as color unless its settings say linear
file(WRITE "${content}/Logo.png" "png")
file(WRITE "${content}/Models/Rock/Albedo.JPG" "jpeg")
file(WRITE "${content}/Models/Rock/Normal.png" "png")
write_settings("${content}/Models/Rock" "Normal.png" "{ \"colorSpace\": \"linear\" }")
file(WRITE "${content}/Terrain/Height.tga" "tga")
file(WRITE "${content}/Old.bmp" "bmp")

# Left out: hidden files, and everything inside a hidden folder, settings included
file(WRITE "${content}/.DS_Store" "finder")
file(WRITE "${content}/.cache/Thumb.png" "hidden")

ce_sort_application_content("${content}" files textures colorSpaces)

# Relative to the folder, sorted (byte order: upper case before lower case); no .texture.json among the files
expect_equal("${files}" "Art/Logo.psd;UI/Cursor.png;Welcome.txt"
	"ce_sort_application_content: wrong files shipped as they are")
expect_equal("${textures}" "Logo.png;Models/Rock/Albedo.JPG;Models/Rock/Normal.png;Old.bmp;Terrain/Height.tga"
	"ce_sort_application_content: wrong images baked")
expect_equal("${colorSpaces}" "srgb;srgb;linear;srgb;srgb"
	"ce_sort_application_content: each texture's color space, at its index")

# An empty folder: three empty lists, not an error
file(MAKE_DIRECTORY "${WORK_DIR}/Empty")
ce_sort_application_content("${WORK_DIR}/Empty" files textures colorSpaces)
expect_equal("${files}|${textures}|${colorSpaces}" "||" "ce_sort_application_content: an empty folder")

# An image left alone does not clash with a texture of the same name: Logo.png is shipped as it is, beside Logo.ktx2
set(unbaked "${WORK_DIR}/Unbaked")
file(WRITE "${unbaked}/Logo.png" "png")
write_settings("${unbaked}" "Logo.png" "{ \"bake\": false }")
file(WRITE "${unbaked}/Logo.ktx2" "already baked")
ce_sort_application_content("${unbaked}" files textures colorSpaces)
expect_equal("${files}|${textures}" "Logo.ktx2;Logo.png|" "ce_sort_application_content: an image left alone")

# Refused: settings without their image - a renamed or deleted one - and settings beside a file that is not an image
set(orphan "${WORK_DIR}/Orphan")
write_settings("${orphan}" "Gone.png" "{ \"colorSpace\": \"linear\" }")
expect_refused("ce_sort_application_content: settings without their image"
	"'Gone\\.png\\.texture\\.json' holds the settings of 'Gone\\.png', which is not an image of" "-DRUN_SORT=${orphan}")

set(notImage "${WORK_DIR}/NotImage")
file(WRITE "${notImage}/Welcome.txt" "text")
write_settings("${notImage}" "Welcome.txt" "{ \"bake\": false }")
expect_refused("ce_sort_application_content: settings beside a text file"
	"'Welcome\\.txt\\.texture\\.json' holds the settings of 'Welcome\\.txt'" "-DRUN_SORT=${notImage}")

# Refused: two files shipped at one path, naming both
set(sameName "${WORK_DIR}/SameName")
file(WRITE "${sameName}/Logo.jpg" "jpeg")
file(WRITE "${sameName}/Logo.png" "png")
expect_refused("ce_sort_application_content: two images of one name"
	"'Logo\\.png' and 'Logo\\.jpg' would both be shipped as 'Logo\\.ktx2'" "-DRUN_SORT=${sameName}")

set(alreadyBaked "${WORK_DIR}/AlreadyBaked")
file(WRITE "${alreadyBaked}/UI/Icon.png" "png")
file(WRITE "${alreadyBaked}/UI/Icon.ktx2" "already baked")
expect_refused("ce_sort_application_content: an image and a texture already in the folder"
	"'UI/Icon\\.png' and 'UI/Icon\\.ktx2' would both be shipped as 'UI/Icon\\.ktx2'" "-DRUN_SORT=${alreadyBaked}")

# TEXTURE_FORMATS: each texture is shipped once more per format, and those names are checked too. Without them, a
# Logo.astc.ktx2 the folder holds is one more file; with astc, it is where Logo.png's copy goes
set(readyClash "${WORK_DIR}/ReadyClash")
file(WRITE "${readyClash}/Logo.png" "png")
file(WRITE "${readyClash}/Logo.astc.ktx2" "already baked")
ce_sort_application_content("${readyClash}" files textures colorSpaces)
expect_equal("${files}|${textures}" "Logo.astc.ktx2|Logo.png" "ce_sort_application_content: no copy, no clash")
ce_sort_application_content("${readyClash}" files textures colorSpaces TEXTURE_FORMATS bc7)
expect_equal("${textures}" "Logo.png" "ce_sort_application_content: a BC7 copy does not clash with an ASTC file")
expect_refused("ce_sort_application_content: a copy and a file already in the folder"
	"'Logo\\.png' and 'Logo\\.astc\\.ktx2' would both be shipped as 'Logo\\.astc\\.ktx2'"
	"-DRUN_SORT=${readyClash}" "-DRUN_SORT_FORMATS=astc")

# Two images whose names meet only through a copy: Logo.astc.png bakes into the file Logo.png's ASTC copy is
set(copyClash "${WORK_DIR}/CopyClash")
file(WRITE "${copyClash}/Logo.png" "png")
file(WRITE "${copyClash}/Logo.astc.png" "png")
expect_refused("ce_sort_application_content: a copy and another image's texture"
	"would both be shipped as 'Logo\\.astc\\.ktx2'" "-DRUN_SORT=${copyClash}" "-DRUN_SORT_FORMATS=astc")

# Without case, as the file systems of macOS and Windows compare names
set(otherCase "${WORK_DIR}/OtherCase")
file(WRITE "${otherCase}/Logo.png" "png")
file(WRITE "${otherCase}/logo.KTX2" "already baked")
expect_refused("ce_sort_application_content: names that differ only by case"
	"'Logo\\.png' and 'logo\\.KTX2' would both be shipped as 'Logo\\.ktx2'" "-DRUN_SORT=${otherCase}")
