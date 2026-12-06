#
# Module: CelestialEngine/Engine/Source/Runtime/Async
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-12-02
# Updated by: Catalin Chirosca
# Updated: 2026-12-06
#

# region Headers

set(CHAIN_HEADERS
	src/include/CelestialEngine/Async/Chain/Chain.hpp
	src/include/CelestialEngine/Async/Chain/WhenAll.hpp
)

set(COROUTINE_HEADERS
	src/include/CelestialEngine/Async/Coroutine/Awaiter.hpp
	src/include/CelestialEngine/Async/Coroutine/Task.hpp
	src/include/CelestialEngine/Async/Coroutine/TaskScope.hpp
)

set(JOB_HEADERS
	src/include/CelestialEngine/Async/Job/JobHandle.hpp
	src/include/CelestialEngine/Async/Job/JobPriority.hpp
	src/include/CelestialEngine/Async/Job/JobSystem.hpp
)

set(MAINTHREAD_HEADERS
	src/include/CelestialEngine/Async/MainThread/MainThreadQueue.hpp
)

set(HEADERS
	${CHAIN_HEADERS}
	${COROUTINE_HEADERS}
	${JOB_HEADERS}
	${MAINTHREAD_HEADERS}

	src/include/CelestialEngine/Async/Async.hpp
)

# endregion

# region Sources

set(COROUTINE_SOURCES
	src/source/CelestialEngine/Async/Coroutine/TaskScope.cpp
)

set(JOB_SOURCES
	src/source/CelestialEngine/Async/Job/JobSystem.cpp
)

set(MAINTHREAD_SOURCES
	src/source/CelestialEngine/Async/MainThread/MainThreadQueue.cpp
)

set(SOURCES
	${JOB_SOURCES}
	${COROUTINE_SOURCES}
	${MAINTHREAD_SOURCES}
)

# endregion

add_library(CE_Async SHARED
	${HEADERS}
	${SOURCES}
)

set_target_properties(CE_Async PROPERTIES
	LINKER_LANGUAGE CXX
	VERSION ${PROJECT_VERSION}
	SOVERSION ${PROJECT_VERSION}
)

# Keeps Out/<config>/ down to just executables: the library goes to its DLL/ subfolder on Windows and Linux, and to
# <build>/Modules/<config>/ on macOS (see ce_set_module_library_output)
ce_set_module_library_output(CE_Async)

# Lets it find its own sibling module libraries wherever it ends up (DLL/, beside a Tests/*.exe, or
# CelestialEngine.app/Contents/Frameworks)
ce_configure_module_library_rpath(CE_Async)

# Work on other threads, and the way back to the main one - knowing nothing of what the work is: no file system, no
# graphics, no logger. Types for the integer aliases (u32) the headers use; nothing else, so IO, Core and a command-line
# tool can all build on it.
target_link_libraries(CE_Async PUBLIC
	CE_Config
	CE_Define
	CE_Types
)

# The worker threads. Nothing to link on macOS, where threads are part of the C library; on Linux with an older glibc
# this is what brings in pthread. PRIVATE: std::jthread in the headers needs no library of its own, the threads are
# started and joined in JobSystem.cpp.
find_package(Threads REQUIRED)
target_link_libraries(CE_Async PRIVATE
	Threads::Threads
)

target_include_directories(CE_Async PUBLIC
	src/include
)

# Engine-internal: unlocks the CE_CORE_* logging macros (see CE_Internal in CelestialEngineMacros.cmake)
target_link_libraries(CE_Async PRIVATE
	CE_Internal
)

target_compile_definitions(CE_Async PRIVATE
	CE_ASYNC_EXPORTS
)
