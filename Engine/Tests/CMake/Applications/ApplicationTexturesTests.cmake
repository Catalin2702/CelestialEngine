#
# Module: CelestialEngine/Engine/Tests/CMake/Applications
# File: ApplicationTexturesTests.cmake
# Created by: Catalin Chirosca
# Created: 2026-12-08
# Updated by: Catalin Chirosca
# Updated: 2026-12-08
#

# ce_collect_application_textures (Engine/CMake/CEApplication.cmake), run as a script: builds a fake TEXTURES folder and
# checks which of its files the function keeps for baking. A failed check stops with FATAL_ERROR, which fails the test

include("${CE_ENGINE_CMAKE_DIR}/CEApplication.cmake")
include("${SUPPORT_DIR}/Expect.cmake")

# Kept: every image the texture compiler decodes, whatever the case of its extension, in nested folders too
file(WRITE "${WORK_DIR}/Textures/Logo.png" "png")
file(WRITE "${WORK_DIR}/Textures/UI/Button.JPG" "jpeg")
file(WRITE "${WORK_DIR}/Textures/UI/Icon.jpeg" "jpeg")
file(WRITE "${WORK_DIR}/Textures/Deep/Normal.tga" "tga")
file(WRITE "${WORK_DIR}/Textures/Old.bmp" "bmp")

# Left out: what is not an image (with a warning), hidden files, and everything inside a hidden folder
file(WRITE "${WORK_DIR}/Textures/Notes.txt" "not an image")
file(WRITE "${WORK_DIR}/Textures/Logo.psd" "not decoded")
file(WRITE "${WORK_DIR}/Textures/.DS_Store" "finder")
file(WRITE "${WORK_DIR}/Textures/.cache/Thumb.png" "hidden")

ce_collect_application_textures("${WORK_DIR}/Textures" images)

# Relative to the folder, sorted (byte order: upper case before lower case)
expect_equal("${images}" "Deep/Normal.tga;Logo.png;Old.bmp;UI/Button.JPG;UI/Icon.jpeg"
	"ce_collect_application_textures: wrong images")

# An empty folder is an empty list, not an error
file(MAKE_DIRECTORY "${WORK_DIR}/Empty")
ce_collect_application_textures("${WORK_DIR}/Empty" none)
expect_equal("${none}" "" "ce_collect_application_textures: an empty folder must give no images")
