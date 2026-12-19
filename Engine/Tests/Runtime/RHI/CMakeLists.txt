#
# Module: CelestialEngine/Engine/Tests/Runtime/RHI
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-11-24
# Updated by: Catalin Chirosca
# Updated: 2026-12-19
#

enable_testing()

set(SOURCES
	src/RHIHeadersTests.cpp

	# Buffer
	src/RHI/Buffer/BufferLayoutTests.cpp

	# Command
	src/RHI/Command/RenderPassDescriptorTests.cpp
	src/RHI/Command/ViewportTests.cpp

	# Conversion, tested only where its backend is compiled (CE_RENDER_BACKENDS)
	$<$<BOOL:${CE_RENDER_OPENGL}>:
		src/RHI/Conversion/Platforms/Common/OpenGl/OpenGlConversionTests.cpp
	>

	# Device: the Apple Silicon facts the Metal backend is written on, asked of the real GPU
	$<$<BOOL:${CE_RENDER_METAL}>:
		src/RHI/Device/Platforms/Mac/Metal/AppleSiliconTests.cpp
	>

	# Pipeline
	src/RHI/Pipeline/PipelineDescriptorTests.cpp
	$<$<BOOL:${CE_RENDER_METAL}>:
		src/RHI/Pipeline/Platforms/Mac/Metal/MetalPipelineCacheTests.cpp
	>

	# Shader: what the compiled shaders declare against the slots and layouts of the C++ side
	src/RHI/Shader/ShaderReflectionTests.cpp

	# Shader, missing: what each backend answers when the package holds no shaders
	$<$<BOOL:${CE_RENDER_OPENGL}>:
		src/RHI/Shader/Platforms/Common/OpenGl/OpenGlMissingShaderTests.cpp
	>
	$<$<BOOL:${CE_RENDER_METAL}>:
		src/RHI/Shader/Platforms/Mac/Metal/MetalMissingShaderTests.cpp
	>

	# Texture
	src/RHI/Texture/SamplerDescriptorTests.cpp
	src/RHI/Texture/TextureDescriptorTests.cpp

	# Upload: the ticket everywhere, each backend's queue only where it is compiled. The Metal one runs on the real GPU
	src/RHI/Upload/TextureFileSourceTests.cpp
	src/RHI/Upload/UploadTicketTests.cpp
	$<$<BOOL:${CE_RENDER_OPENGL}>:
		src/RHI/Upload/Platforms/Common/OpenGl/OpenGlUploadQueueTests.cpp
	>

	$<$<BOOL:${CE_RENDER_METAL}>:
		src/RHI/Upload/Platforms/Mac/Metal/MetalUploadQueueTests.cpp
	>
)

add_executable(CE_TestsRHI
	${SOURCES}
)

set_target_properties(CE_TestsRHI PROPERTIES
	LINKER_LANGUAGE CXX
)

# Modules: CE_RHI alone - not CE_Core - so these tests also prove the RHI builds and links without the rest of the
# engine above it. CE_Tools for the logger ViewportTests starts; CE_IO for the folder the Metal file uploads read from
# (the RHI links it privately, so its headers do not reach the tests on their own)
target_link_libraries(CE_TestsRHI PRIVATE
	CE_Config
	CE_TestConfig
	CE_IO
	CE_RHI
	CE_Tools
	CE_Vendor_SpdLog
)

# glad is private to CE_RHI; the conversion tests compare against the GL constants themselves
if (CE_RENDER_OPENGL)
	target_link_libraries(CE_TestsRHI PRIVATE
		CE_Vendor_Glad
	)
endif ()

# Third-party
target_link_libraries(CE_TestsRHI PRIVATE
	GTest::gtest_main
)

# The reflection tests read what CE_ShaderCompiler generated (Engine/Shaders): built first, and found where Engine/Shaders
# put it
add_dependencies(CE_TestsRHI
	CE_Shaders
)

target_compile_definitions(CE_TestsRHI PRIVATE
	CE_SHADERS_GENERATED_DIR="${CE_SHADERS_GENERATED_DIR}"
)

add_test(NAME RHITests
	COMMAND CE_TestsRHI
	WORKING_DIRECTORY $<TARGET_FILE_DIR:CE_TestsRHI>
)

set_tests_properties(RHITests PROPERTIES
	LABELS "Engine;RHI"
)

# Builds into Out/<config>/Tests/, and finds the module libraries:
# Windows via delay-load bootstrap, Linux via RPATH into ../DLL/, macOS via its own sibling copies
# (see Engine/CMake/CEApplication.cmake / CelestialEngineMacros.cmake for details)
ce_set_output_subdirectory(CE_TestsRHI Tests)
ce_enable_dll_bootstrap(CE_TestsRHI)
ce_set_dll_search_rpath(CE_TestsRHI "../DLL")
ce_embed_apple_modules_beside(CE_TestsRHI Tests)
