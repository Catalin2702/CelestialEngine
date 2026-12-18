#
# Module: CelestialEngine/Engine/Source/Runtime/Utility
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-03-21
# Updated by: Catalin Chirosca
# Updated: 2026-12-18
#

set(HEADERS
	# Delegate
	src/include/CelestialEngine/Utility/Delegate/Delegate.hpp
	src/include/CelestialEngine/Utility/Delegate/Dispatcher.hpp

	# Hash
	src/include/CelestialEngine/Utility/Hash/Fnv1a.hpp

	# Manipulation
	src/include/CelestialEngine/Utility/Manipulation/String.hpp

	# Range
	src/include/CelestialEngine/Utility/Range/Enumerate.hpp

	# Time
	src/include/CelestialEngine/Utility/Time/Chronometer.hpp

	# Main
	src/include/CelestialEngine/Utility/Utility.hpp
)

set(SOURCES
	# Delegate
	src/source/CelestialEngine/Utility/Delegate/Dispatcher.cpp

	# Manipulation
	src/source/CelestialEngine/Utility/Manipulation/String.cpp

	# Time
	src/source/CelestialEngine/Utility/Time/Chronometer.cpp
)

add_library(CE_Utility SHARED
	${HEADERS}
	${SOURCES}
)

set_target_properties(CE_Utility PROPERTIES
	LINKER_LANGUAGE CXX
	VERSION ${PROJECT_VERSION}
	SOVERSION ${PROJECT_VERSION}
)

# Keeps Out/<config>/ down to just executables: the library goes to its DLL/ subfolder on Windows and Linux, and to
# <build>/Modules/<config>/ on macOS (see ce_set_module_library_output)
ce_set_module_library_output(CE_Utility)

# Lets it find its own sibling module libraries wherever it ends up (DLL/, beside a Tests/*.exe, or
# CelestialEngine.app/Contents/Frameworks)
ce_configure_module_library_rpath(CE_Utility)

# Generic helpers only - delegates and dispatchers, ranges, strings, time - so anything can link it, a command-line tool
# included: no window, no graphics API, no ImGui. What only an application needs (the command line options, Config, the
# ImGui glue) lives in Core
target_link_libraries(CE_Utility PUBLIC
	CE_Config
	CE_Define
	CE_Tools
	CE_Types
)

target_include_directories(CE_Utility PUBLIC
	src/include
)

# Engine-internal: unlocks the CE_CORE_* logging macros (see CE_Internal in CelestialEngineMacros.cmake)
target_link_libraries(CE_Utility PRIVATE
	CE_Internal
)

target_compile_definitions(CE_Utility PRIVATE
	CE_UTILITY_EXPORTS
)
