#
# Module: CelestialEngine/Engine/Source/Runtime/Native
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-03-02
# Updated by: Catalin Chirosca
# Updated: 2026-12-22
#

cmake_minimum_required(VERSION 4.1)

add_library(CE_Native INTERFACE)

# One folder per platform under src/include/CelestialEngine/Native/Platforms and src/source/CelestialEngine/Native/Platforms: Apple (CE_Apple, below) and Windows
# (DllSearchBootstrap.cpp, compiled into each executable by ce_enable_dll_bootstrap, not into a library)
if(APPLE)
	set(APPLE_HEADERS
		src/include/CelestialEngine/Native/Platforms/Apple/Apple.hpp
	)

	# CE_Apple is the platform layer - AppKit, Foundation, MetalKit, QuartzCore through metal-cpp, and metal-cpp's own
	# implementation - built whatever the backends. It knows no ImGui: the bridge to ImGui's Metal backend lives in Core,
	# beside the layer that uses it, so the RHI (which links CE_Apple for metal-cpp) does not drag ImGui along
	set(APPLE_METALCPP_HEADERS
		src/include/CelestialEngine/Native/Platforms/Apple/MetalCpp/MetalCpp.hpp

		# AppKit
		src/include/CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsApplicationDelegate.hpp
		src/include/CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsViewEventDispatcher.hpp
		src/include/CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsWindowColorSpace.hpp
		src/include/CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsWindowEventDispatcher.hpp

		# Foundation
		src/include/CelestialEngine/Native/Platforms/Apple/MetalCpp/Foundation/NsAutoreleasePool.hpp

		# MetalKit
		src/include/CelestialEngine/Native/Platforms/Apple/MetalCpp/MetalKit/MtkViewDelegate.hpp

		# QuartzCore
		src/include/CelestialEngine/Native/Platforms/Apple/MetalCpp/QuartzCore/CaMetalDisplayLinkDelegate.hpp
	)

	# Objective-C++, for the Apple APIs metal-cpp does not wrap: CADisplayLink on an NSView (macOS 14). Compiled with
	# ARC, which the sources are written for: without it, every object they create would leak
	set(APPLE_QUARTZCORE_HEADERS
		src/include/CelestialEngine/Native/Platforms/Apple/QuartzCore/ViewDisplayLink.hpp
	)

	set(APPLE_METALCPP_SOURCES
		# AppKit
		src/source/CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsApplicationDelegate.cpp
		src/source/CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsViewEventDispatcher.cpp
		src/source/CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsWindowColorSpace.cpp
		src/source/CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsWindowEventDispatcher.cpp

		# Implementation
		src/source/CelestialEngine/Native/Platforms/Apple/MetalCpp/Implementation/MetalCppImplementation.cpp

		# MetalKit
		src/source/CelestialEngine/Native/Platforms/Apple/MetalCpp/MetalKit/MtkViewDelegate.cpp

		# QuartzCore
		src/source/CelestialEngine/Native/Platforms/Apple/MetalCpp/QuartzCore/CaMetalDisplayLinkDelegate.cpp
	)

	set(APPLE_QUARTZCORE_SOURCES
		src/source/CelestialEngine/Native/Platforms/Apple/QuartzCore/ViewDisplayLink.mm
	)

	set_source_files_properties(${APPLE_QUARTZCORE_SOURCES} PROPERTIES
		COMPILE_OPTIONS -fobjc-arc
	)

	set(HEADERS
		${APPLE_HEADERS}
		${APPLE_METALCPP_HEADERS}
		${APPLE_QUARTZCORE_HEADERS}
	)

	set(SOURCES
		${APPLE_METALCPP_SOURCES}
		${APPLE_QUARTZCORE_SOURCES}
	)

	# Create the CE_Apple library (interface library since it aggregates platform-specific APIs)
	add_library(CE_Apple SHARED
		${HEADERS}
		${SOURCES}
	)

	set_target_properties(CE_Apple PROPERTIES
		LINKER_LANGUAGE CXX
		VERSION ${PROJECT_VERSION}
		SOVERSION ${PROJECT_VERSION}
	)

	# Define for the export macros its headers use, Utility for the Dispatcher its delegates expose. No Tools: nothing in
	# CE_Apple logs
	target_link_libraries(CE_Apple PUBLIC
		CE_Config
		CE_Define
		CE_Utility
	)

	target_link_libraries(CE_Apple PRIVATE
		CE_Internal
	)

	# Vendor libraries
	target_link_libraries(CE_Apple PUBLIC
		CE_Vendor_MetalCpp
	)

	target_compile_definitions(CE_Apple PRIVATE
		CE_APPLE_EXPORTS
	)

	# The root is src/include, like every other module: the headers are included as "Native/Platforms/Apple/..."
	target_include_directories(CE_Apple PUBLIC
		src/include/
	)

	# Built into the build tree like every other module library, so nothing lands next to
	# CelestialEngine.app (see ce_set_module_library_output); ce_bundle_apple_frameworks /
	# ce_embed_apple_modules_beside copy it out of there on demand. It still needs its own
	# @loader_path RPATH so it finds its sibling module libraries wherever it ends up
	ce_set_module_library_output(CE_Apple)
	ce_configure_module_library_rpath(CE_Apple)
endif()

target_link_libraries(CE_Native INTERFACE
	CE_Config
)

# Platform-specific
target_link_libraries(CE_Native INTERFACE
	$<$<PLATFORM_ID:Darwin>:
		CE_Apple
	>
)
