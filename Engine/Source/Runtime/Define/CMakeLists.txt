#
# Module: CelestialEngine/Engine/Source/Runtime/Define
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-02-17
# Updated by: Catalin Chirosca
# Updated: 2026-12-02
#

set(HEADERS
	src/include/CelestialEngine/Define/Bind.hpp
	src/include/CelestialEngine/Define/Config.hpp
	src/include/CelestialEngine/Define/CoreLog.hpp
	src/include/CelestialEngine/Define/DynamicLinker.hpp
	src/include/CelestialEngine/Define/Log.hpp
	src/include/CelestialEngine/Define/LogDetail.hpp

	# Main
	src/include/CelestialEngine/Define/Define.hpp
)

add_library(CE_Define INTERFACE
	${HEADERS}
)

set_target_properties(CE_Define PROPERTIES
	LINKER_LANGUAGE CXX
	VERSION ${PROJECT_VERSION}
	SOVERSION ${PROJECT_VERSION}
)

# Modules
target_link_libraries(CE_Define INTERFACE
	CE_Config
)

target_include_directories(CE_Define INTERFACE
	src/include
)
