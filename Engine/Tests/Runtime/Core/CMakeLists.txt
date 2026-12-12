#
# Module: CelestialEngine/Engine/Tests/Runtime/Core
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-03-03
# Updated by: Catalin Chirosca
# Updated: 2026-12-12
#

set(CORE_SOURCES
	src/Core/CoreHeadersTests.cpp
	src/Core/VersionTests.cpp
)
set(CMD_SOURCES
	src/Core/CMD/CommandLineTests.cpp
	src/Core/CMD/WindowCMDTests.cpp
)

set(CONFIG_SOURCES
	src/Core/Config/ConfigTests.cpp
)

set(INPUT_SOURCES
	src/Core/Input/InputTests.cpp
	src/Core/Input/KeyShortcutTests.cpp
)

set(LAYERS_SOURCES
	src/Core/Layers/LayerStackTests.cpp
	src/Core/Layers/LayerTests.cpp

	# ImGui
	src/Core/Layers/ImGui/ImGuiKeyTests.cpp
	$<$<BOOL:${CE_RENDER_METAL}>:
		src/Core/Layers/ImGui/Platforms/Mac/Metal/ImGuiMetalBridgeTests.cpp
	>
)

set(MAINHUB_SOURCES
	# Events
	src/Core/Hub/Events/EventHubDispatcherTests.cpp
	# One per compiled-in window backend (CE_RENDER_BACKENDS)
	$<$<BOOL:${CE_WINDOW_GLFW}>:
		src/Core/Hub/Events/Platforms/Common/Glfw/GlfwEventHubDispatcherTests.cpp
		src/Core/Hub/Events/Platforms/Common/Glfw/GlfwKeyCodeTests.cpp
	>

	$<$<BOOL:${CE_WINDOW_COCOA}>:
		src/Core/Hub/Events/Platforms/Mac/Cocoa/CocoaEventHubDispatcherTests.cpp
		src/Core/Hub/Events/Platforms/Mac/Cocoa/CocoaKeyCodeTests.cpp
	>
)

set(RENDER_SOURCES
	# Camera
	src/Core/Render/Camera/FreeCameraControllerTests.cpp
	src/Core/Render/Camera/MouseLookTests.cpp

	# Renderer
	src/Core/Render/Renderer/ForwardRendererTests.cpp
	src/Core/Render/Renderer/RenderStatsTests.cpp

	# Texture
	src/Core/Render/Texture/BakedTextureTests.cpp
	src/Core/Render/Texture/ImageTests.cpp
)

add_executable(CE_TestsCore
	${CORE_SOURCES}
	${CMD_SOURCES}
	${CONFIG_SOURCES}
	${INPUT_SOURCES}
	${LAYERS_SOURCES}
	${MAINHUB_SOURCES}
	${RENDER_SOURCES}
)

set_target_properties(CE_TestsCore PROPERTIES
	LINKER_LANGUAGE CXX
)

# BakedTextureTests reads real files, baked by CE_TextureCompiler from data/BakedTexture/Gradient.png (8x8, with alpha)
# the way the build bakes an application's CONTENT: UASTC in both color spaces, raw, and the GPU-ready copies of
# TEXTURE_FORMATS (ASTC in both color spaces, BC7 as color). Files the tool writes, not
# bytes put together by hand: libktx checks the whole format, data format descriptor included. Sources of the target,
# so building the tests bakes them, and baked again whenever the tool or the image changes
set(BAKED_TEXTURE_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/data/BakedTexture/Gradient.png)
set(BAKED_TEXTURE_DIR ${CMAKE_CURRENT_BINARY_DIR}/BakedTextures)
set(BAKED_TEXTURE_FILES "")

foreach (variant IN ITEMS "UastcSrgb uastc srgb" "UastcLinear uastc linear" "RawSrgb raw srgb" "RawLinear raw linear"
	"AstcSrgb astc srgb" "AstcLinear astc linear" "Bc7Srgb bc7 srgb")
	separate_arguments(variant)
	list(GET variant 0 name)
	list(GET variant 1 encoding)
	list(GET variant 2 colorSpace)

	add_custom_command(
		OUTPUT ${BAKED_TEXTURE_DIR}/${name}.ktx2
		COMMAND $<TARGET_FILE:CE_TextureCompiler>
			--input ${BAKED_TEXTURE_SOURCE}
			--output ${BAKED_TEXTURE_DIR}/${name}.ktx2
			--encoding ${encoding}
			--color-space ${colorSpace}
		DEPENDS CE_TextureCompiler ${BAKED_TEXTURE_SOURCE}
		COMMENT "Baking ${name}.ktx2 for CE_TestsCore"
		VERBATIM
	)
	list(APPEND BAKED_TEXTURE_FILES ${BAKED_TEXTURE_DIR}/${name}.ktx2)
endforeach ()

target_sources(CE_TestsCore PRIVATE
	${BAKED_TEXTURE_FILES}
)

target_compile_definitions(CE_TestsCore PRIVATE
	CE_TEST_BAKED_TEXTURE_DIR="${BAKED_TEXTURE_DIR}"
)

# For the helpers shared by several test files (TestEventHub.hpp)
target_include_directories(CE_TestsCore PRIVATE
	src
)

# Modules
target_link_libraries(CE_TestsCore PRIVATE
	CE_Config
	CE_TestConfig
	CE_Core
	# ImageTests mounts a temporary directory: CE_Core links CE_IO privately, so the test brings it itself
	CE_IO
	CE_Vendor_SpdLog
)

# Third-party
target_link_libraries(CE_TestsCore PRIVATE
	GTest::gtest_main
)

# The GLFW hub tests use GLFW's key and action constants. CE_Core links GLFW privately, so the test brings its own
# headers; only macros are used, so no GLFW code is pulled into the executable
if (CE_WINDOW_GLFW)
	target_link_libraries(CE_TestsCore PRIVATE
		CE_Vendor_Glfw
	)
endif ()

add_test(NAME CoreTests
	COMMAND CE_TestsCore
	WORKING_DIRECTORY $<TARGET_FILE_DIR:CE_TestsCore>
)

set_tests_properties(CoreTests PROPERTIES
	LABELS "Engine;Core"
)

# Builds into Out/<config>/Tests/, and finds the module libraries:
# Windows via delay-load bootstrap, Linux via RPATH into ../DLL/, macOS via its own sibling copies
# (see Engine/CMake/CEApplication.cmake / CelestialEngineMacros.cmake for details)
ce_set_output_subdirectory(CE_TestsCore Tests)
ce_enable_dll_bootstrap(CE_TestsCore)
ce_set_dll_search_rpath(CE_TestsCore "../DLL")
ce_embed_apple_modules_beside(CE_TestsCore Tests)
