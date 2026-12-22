#
# Module: CelestialEngine/Engine/Tests/Runtime/Native
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-03-02
# Updated by: Catalin Chirosca
# Updated: 2026-12-22
#

enable_testing()

# Added on Apple only (Engine/Tests/CMakeLists.txt): every test here is CE_Apple's
set(SOURCES
	src/Apple/AppleHeadersTests.cpp
	src/Apple/MetalCpp/AppKit/NsViewEventDispatcherTests.cpp
	src/Apple/MetalCpp/AppKit/NsWindowEventDispatcherTests.cpp
	src/Apple/MetalCpp/MetalKit/MtkViewDelegateTests.cpp
	src/Apple/QuartzCore/ViewDisplayLinkTests.cpp
)

add_executable(CE_TestsNative
	${SOURCES}
)

# Modules
target_link_libraries(CE_TestsNative PRIVATE
	CE_Config
	CE_TestConfig
	CE_Native
)

# Third-party
target_link_libraries(CE_TestsNative PRIVATE
	GTest::gtest_main
)

add_test(NAME NativeTests
	COMMAND CE_TestsNative
	WORKING_DIRECTORY $<TARGET_FILE_DIR:CE_TestsNative>
)

set_tests_properties(NativeTests PROPERTIES
	LABELS "Engine;Native"
)

# Builds into Out/<config>/Tests/, with its own copies of the module libraries beside it (macOS only, so none of the
# Windows/Linux DLL search helpers the other test executables call)
ce_set_output_subdirectory(CE_TestsNative Tests)
ce_embed_apple_modules_beside(CE_TestsNative Tests)
