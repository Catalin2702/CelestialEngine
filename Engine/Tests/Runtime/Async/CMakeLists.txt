#
# Module: CelestialEngine/Engine/Tests/Runtime/Async
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-12-02
# Updated by: Catalin Chirosca
# Updated: 2026-12-06
#

enable_testing()

set(SOURCES
	src/AsyncHeadersTests.cpp

	# Chain
	src/Async/Chain/ChainTests.cpp
	src/Async/Chain/WhenAllTests.cpp

	# Coroutine
	src/Async/Coroutine/AwaiterTests.cpp
	src/Async/Coroutine/TaskScopeTests.cpp
	src/Async/Coroutine/TaskTests.cpp

	# Job
	src/Async/Job/JobHandleTests.cpp
	src/Async/Job/JobSystemTests.cpp

	# MainThread
	src/Async/MainThread/MainThreadQueueTests.cpp
)

add_executable(CE_TestsAsync
	${SOURCES}
)

set_target_properties(CE_TestsAsync PROPERTIES
	LINKER_LANGUAGE CXX
)

# Modules
target_link_libraries(CE_TestsAsync PRIVATE
	CE_Async
	CE_Config
	CE_TestConfig
)

# Third-party
target_link_libraries(CE_TestsAsync PRIVATE
	GTest::gtest_main
)

add_test(NAME AsyncTests
	COMMAND CE_TestsAsync
	WORKING_DIRECTORY $<TARGET_FILE_DIR:CE_TestsAsync>
)

set_tests_properties(AsyncTests PROPERTIES
	LABELS "Engine;Async"
)

# Builds into Out/<config>/Tests/, and finds the module libraries:
# Windows via delay-load bootstrap, Linux via RPATH into ../DLL/, macOS via its own sibling copies
# (see Engine/CMake/CEApplication.cmake / CelestialEngineMacros.cmake for details)
ce_set_output_subdirectory(CE_TestsAsync Tests)
ce_enable_dll_bootstrap(CE_TestsAsync)
ce_set_dll_search_rpath(CE_TestsAsync "../DLL")
ce_embed_apple_modules_beside(CE_TestsAsync Tests)
