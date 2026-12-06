//
// Module: CelestialEngine/Engine/Source/Runtime/Types/Window
// File: WindowProps.hpp
// Created by: Catalin Chirosca
// Created: 2026-02-21
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_TYPES_WINDOW_WINDOWPROPS_HPP
#define CE_TYPES_WINDOW_WINDOWPROPS_HPP

#include "CelestialEngine/Define/Define.hpp"
#include "CelestialEngine/Types/Render/GraphicsApi.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <format>
#include <string>
#include <string_view>


namespace CE::Types {

/**
 * @enum WindowApi
 * @brief Enumeration of supported windowing APIs
 * @details Defines the windowing APIs that can be used for creating and managing windows.
 *			Includes options for GLFW (cross-platform), Win32 (Windows), X11 (Linux), Wayland (Linux) and Cocoa (macOS)
 */
enum class WindowApi: u8 {
	None = 0,           ///< No window API specified
	GLFW = BIT(0),          ///< GLFW windowing library
	Cocoa = BIT(1),          ///< Cocoa (macOS)
	Win32 = BIT(2),          ///< Win32 API (Windows)
	X11 = BIT(3),          ///< X11 (Linux)
	Wayland = BIT(4),         ///< Wayland (Linux)
};

/**
 * @brief The flags set in both
 * @param x The first set
 * @param y The second set
 * @return WindowApi Their intersection
 */
constexpr WindowApi operator & (WindowApi x, WindowApi y) {
	return static_cast<WindowApi>(static_cast<u8>(x) & static_cast<u8>(y));
}

/**
 * @brief The flags set in either
 * @param x The first set
 * @param y The second set
 * @return WindowApi Their union
 */
constexpr WindowApi operator | (WindowApi x, WindowApi y) {
	return static_cast<WindowApi>(static_cast<u8>(x) | static_cast<u8>(y));
}

/**
 * @brief The flags set in exactly one
 * @param x The first set
 * @param y The second set
 * @return WindowApi Their symmetric difference
 */
constexpr WindowApi operator ^ (WindowApi x, WindowApi y) {
	return static_cast<WindowApi>(static_cast<u8>(x) ^ static_cast<u8>(y));
}

/**
 * @brief Whether the two sets share a flag
 * @param x The first set
 * @param y The second set
 * @return bool True when x & y is not None
 */
constexpr bool HasAnyFlags(const WindowApi x, const WindowApi y) {
	return (x & y) != WindowApi::None;
}

/**
 * @struct WindowProps
 * @brief Structure holding window creation properties
 * @details Contains all necessary information to create and configure a window,
 *			including title, dimensions, and VSync setting
 */
struct CE_TYPES_API WindowProps {
	std::string title;        ///< Window title displayed in the title bar
	unsigned int width = 0;       ///< Window width in pixels
	unsigned int height = 0;      ///< Window height in pixels
	unsigned int refreshRate = 0;     ///< Target frame rate used when VSync is off (0 = uncapped). When VSync is on, the display's actual refresh rate is used instead
	bool VSync = false;        ///< Vertical synchronization enabled/disabled
	GraphicsApi graphicsApi = GraphicsApi::None; ///< Graphics API to be used for rendering
	WindowApi windowApi = WindowApi::None;   ///< Windowing API to be used for window management

	/**
	 * @brief Default constructor
	 * @details Initializes the WindowProps structure with default values:
	 *			title = "", width = 0, height = 0, VSync = false, graphicsApi = None
	 */
	WindowProps() = default;
	/**
	 * @brief Constructor
	 * @param title Window title string
	 * @param width Window width in pixels
	 * @param height Window height in pixels
	 * @param VSync Enable or disable vertical synchronization
	 * @param refreshRate Refresh rate
	 * @param graphicsApi Graphics API to use for rendering
	 * @param windowApi Windowing API to use for window management
	 * @details Initializes the WindowProps structure with the provided values.
	 *			This structure is used to pass configuration parameters when creating a window
	 */
	WindowProps(const std::string& title, unsigned int width, unsigned int height, bool VSync, unsigned int refreshRate, GraphicsApi graphicsApi, WindowApi windowApi);
};

/**
 * @brief Checks if the specified window API is supported on the current platform
 * @param api Window API to check
 * @return bool True if the window API is supported, false otherwise
 * @details This function checks if the given window API is supported on the current platform.
 *			For example, Cocoa is only supported on macOS, while Win32 is only supported on Windows
 */
CE_TYPES_API bool IsWindowApiSupported(const WindowApi& api);

/**
 * @brief Checks if the specified graphics API is compatible with the specified window API
 * @param graphicsApi Graphics API to check
 * @param windowApi Window API to check
 * @return bool True if the graphics API is compatible with the window API, false otherwise
 * @details This function checks if the given graphics API can be used with the given window API.
 *			For example, OpenGL and Vulkan are generally compatible with GLFW, while Metal is only compatible with Cocoa on macOS
 */
CE_TYPES_API bool IsGraphicsApiCompatible(const GraphicsApi& graphicsApi, const WindowApi& windowApi);

/**
 * @brief Checks if the specified window API was compiled into this build of the engine
 * @param api Window API to check
 * @return bool True if the engine library contains this window backend, false otherwise
 * @details Window backends are not chosen directly: they follow CE_RENDER_BACKENDS (GLFW with OpenGL or Vulkan, Cocoa
 *			with Metal). Narrower than IsWindowApiSupported, which answers for the OS
 */
CE_TYPES_API bool IsWindowApiCompiled(WindowApi api);

/**
 * @brief Gets the window API a graphics API is paired with when -wa is not given
 * @param graphicsApi The graphics API the window will render with
 * @return WindowApi GLFW for OpenGL and Vulkan, Cocoa for Metal, Win32 for DirectX; None for None
 * @details The pairing the engine builds for that API, not a check that it was compiled in: combine it with
 *			IsWindowApiCompiled for that
 */
CE_TYPES_API WindowApi GetDefaultWindowApi(GraphicsApi graphicsApi);

/**
 * @brief Names a WindowApi, for fmt/spdlog and - through the formatter below - for std::format
 * @param windowApi The value to name
 * @return std::string_view The enumerator's name, or "Unknown Window API" for a value outside the enum
 */
constexpr std::string_view format_as(const WindowApi windowApi) {
	switch (windowApi) {
		case WindowApi::None: return "None";
		case WindowApi::GLFW: return "GLFW";
		case WindowApi::Win32: return "Win32";
		case WindowApi::X11: return "X11";
		case WindowApi::Wayland: return "Wayland";
		case WindowApi::Cocoa: return "Cocoa";
		default: return "Unknown Window API";
	}
}

}

template <>
struct std::formatter<CE::Types::WindowApi>: std::formatter<std::string_view> {
	/**
	 * @brief Formats the WindowApi as format_as writes it
	 * @param value The value to format
	 * @param ctx The format context
	 * @return auto The output iterator past what was written
	 */
	auto format(const CE::Types::WindowApi value, std::format_context& ctx) const {
		return std::formatter<std::string_view>::format(format_as(value), ctx);
	}
};

#endif //CE_TYPES_WINDOW_WINDOWPROPS_HPP
