//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Window/Platforms/Common/Glfw
// File: GlfwWindow.hpp
// Created by: Catalin Chirosca
// Created: 2026-02-17
// Updated by: Catalin Chirosca
// Updated: 2026-12-22
//

#pragma once

#ifndef CE_CORE_WINDOW_COMMON_GLFWWINDOW_HPP
#define CE_CORE_WINDOW_COMMON_GLFWWINDOW_HPP

#include "CelestialEngine/Core/Window/I_Window.hpp"
#include "CelestialEngine/Core/Window/Platforms/Common/Glfw/GlfwPlatform.hpp"
#include "CelestialEngine/Core/Window/Platforms/Common/Glfw/GlfwWindowDestructor.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"
#include "CelestialEngine/Utility/Delegate/Dispatcher.hpp"

#if CE_RENDER_OPENGL
#include "CelestialEngine/RHI/Surface/Common/OpenGl/I_OpenGlSurface.hpp"
#endif

#include <chrono>
#include <memory>
#include <source_location>
#include <string_view>
#include <utility>


struct GLFWwindow;

#if CE_RENDER_OPENGL and CE_PLATFORM_MACOS
namespace CE::Native {
class ViewDisplayLink;
}
#endif

namespace CE::Core {

class GlfwWindowEventHandler {
public:
	struct GlfwWindowStateEvents {
		UnicastDispatcher<int, int> onResizeDispatcher;   ///< Window size, in screen coordinates
		UnicastDispatcher<int, int> onFramebufferResizeDispatcher; ///< Drawable size, in backing pixels - what the renderer needs
		UnicastDispatcher<> onCloseDispatcher;
		UnicastDispatcher<int> onFocusDispatcher; ///< Fired by the GLFW focus callback with GLFW_TRUE/GLFW_FALSE
		UnicastDispatcher<Types::CursorMode> onCursorModeDispatcher; ///< Fired by SetCursorMode once the mode is applied
	};

	struct GlfwKeyboardEvents {
		UnicastDispatcher<int, int, int, int> onKeyDispatcher;
		UnicastDispatcher<unsigned int> onCharDispatcher;
	};

	struct GlfwMouseEvents {
		UnicastDispatcher<int, int, int> onMouseButtonDispatcher;
		UnicastDispatcher<f64, f64> onMousePositionDispatcher;
		UnicastDispatcher<int, int, int, f64, f64> onMouseDraggedDispatcher;
		UnicastDispatcher<f64, f64> onMouseWheelScrollDispatcher;
	};

public:
	/**
	 * @brief Forwards the resize callback to the bound listener
	 */
	void DispatchResizeEvent(int width, int height) const;
	/**
	 * @brief Forwards the framebuffer resize callback to the bound listener
	 * @details Separate from the window resize because the two do not always move together: dragging the window onto a
	 *			display with a different scale factor changes the drawable and nothing else
	 */
	void DispatchFramebufferResizeEvent(int width, int height) const;
	/**
	 * @brief Forwards the close callback to the bound listener
	 */
	void DispatchCloseEvent() const;
	/**
	 * @brief Forwards a window focus change to the bound listener (the event hub)
	 * @param focused GLFW_TRUE when the window gained input focus, GLFW_FALSE when it lost it
	 */
	void DispatchFocusEvent(int focused) const;
	/**
	 * @brief Forwards a cursor mode the window has just applied to the bound listener (the event hub)
	 * @details Not a GLFW callback: GLFW reports nothing when glfwSetInputMode changes the cursor, so the window raises
	 *			it itself
	 */
	void DispatchCursorModeEvent(Types::CursorMode cursorMode) const;

	/**
	 * @brief Forwards the key callback to the bound listener
	 */
	void DispatchKeyEvent(int key, int action, int scancode, int mods) const;
	/**
	 * @brief Forwards the char callback to the bound listener
	 */
	void DispatchCharEvent(unsigned int codepoint) const;

	/**
	 * @brief Forwards the mouse button callback to the bound listener
	 */
	void DispatchMouseButtonEvent(int button, int action, int mods) const;
	/**
	 * @brief Forwards the mouse position callback to the bound listener
	 */
	void DispatchMousePositionEvent(f64 xPos, f64 yPos) const;
	/**
	 * @brief Forwards the mouse dragged callback to the bound listener
	 */
	void DispatchMouseDraggedEvent(int button, int action, int mods, f64 xPos, f64 yPos) const;
	/**
	 * @brief Forwards the mouse wheel scroll callback to the bound listener
	 */
	void DispatchMouseWheelScrollEvent(f64 xOffset, f64 yOffset) const;

public:
	GlfwWindowStateEvents windowStateEvents;
	GlfwKeyboardEvents keyboardEvents;
	GlfwMouseEvents mouseEvents;
};

/**
 * @class GlfwWindow
 * @brief Cross-platform window implementation using GLFW
 * @details Concrete implementation of I_Window that uses GLFW for window management, and - when OpenGL is compiled in
 *			(CE_RENDER_OPENGL) - of I_OpenGlSurface so an OpenGL swapchain can present into it. Without OpenGL the
 *			window is created with no client API, the way Vulkan wants it. Works on Windows, Linux and macOS.
 *
 *			It owns one native window and nothing else: the library's own lifetime, its event queue and its window
 *			hints belong to GlfwPlatform, which must outlive every window built from it
 */
class CE_CORE_API GlfwWindow final: public I_WindowBase<Types::WindowApi::GLFW>
#if CE_RENDER_OPENGL
	, public RHI::I_OpenGlSurface
#endif
{
public:
	/**
	 * @brief Creates the native window, fully initialized
	 * @param platform The live GLFW library, which applies the window hints and must outlive this window
	 * @details Taking the platform by reference is what makes the ordering requirement a compile-time one: a window
	 *			cannot be built before the library that hosts it
	 */
	explicit GlfwWindow(const GlfwPlatform& platform);

	GlfwWindow(const GlfwWindow&) = delete;

	/**
	 * @brief Move constructor
	 * @details GLFW keeps the address of the owning GlfwWindow in the native window's user pointer (see _InitWindow), and
	 *			every C callback recovers `this` from it. Moving the object changes that address, so the move re-registers
	 *			the user pointer on the new location: a defaulted move would leave every GLFW callback pointing at the
	 *			moved-from husk. The moved-from window keeps a null native handle and becomes inert
	 */
	GlfwWindow(GlfwWindow&& other) noexcept;

	/**
	 * @brief Destructor
	 * @details Destroys the native window. Terminating GLFW is GlfwPlatform's job, not this one's
	 */
	~GlfwWindow() override;

public:
	GlfwWindow& operator = (const GlfwWindow&) = delete;

	/**
	 * @brief Move assignment
	 * @details Releases the window currently held (if any), then adopts other's native handle and re-registers the GLFW
	 *			user pointer on this object. See the move constructor for why that re-registration is mandatory
	 */
	GlfwWindow& operator = (GlfwWindow&& other) noexcept;

public:
	/**
	 * @brief Makes the window visible and gives it input focus
	 */
	void Show() override;

	/**
	 * @brief Routes every GLFW window and input callback into the hub
	 */
	void ConnectToEventHub(I_EventHubDispatcher& eventHub) override;

	/**
	 * @brief Minimizes the window via glfwIconifyWindow
	 */
	void Miniaturize() override;

	/**
	 * @brief Restores the window via glfwRestoreWindow
	 */
	void Deminiaturize() override;

	/**
	 * @brief Toggles fullscreen by moving the window on/off the monitor video mode
	 */
	void ToggleFullScreen() override;

#if CE_RENDER_OPENGL
	/**
	 * @brief Makes this window's OpenGL context current on the calling thread
	 */
	void MakeContextCurrent() override;

	/**
	 * @brief Presents the back buffer
	 * @details On macOS, with VSync on, first waits for the present slot of the next display refresh
	 *			(_WaitForPresentSlot): the context's own swap interval is left at 0 there, see SetSwapInterval
	 */
	void SwapBuffers() override;
#endif

public:
	/**
	 * @brief Resizes the native window
	 */
	void SetWindowSize(u32 width, u32 height) override;

	/**
	 * @brief Sets the text shown in the window's title bar
	 */
	void SetTitle(std::string_view title) override;

	/**
	 * @brief Sets the cursor mode through GLFW and reports it to the hub
	 * @param cursorMode Normal, hidden or captured
	 */
	void SetCursorMode(Types::CursorMode cursorMode) override;

#if CE_RENDER_OPENGL
	/**
	 * @brief Sets the swap interval on this window's context
	 * @details Makes the context current first: glfwSwapInterval takes no window and applies to whichever context is
	 *			current on the calling thread, so without that the setting could land on another window entirely.
	 *
	 *			On macOS the context's interval stays 0 and a non-zero one turns on the display link instead: the
	 *			context's own VSync releases each swap right at the refresh, while WindowServer is composing, and one
	 *			frame in three never reaches the screen on a 120 Hz display (80 shown out of 120 drawn)
	 */
	void SetSwapInterval(i32 interval) override;
#endif

public:
	/**
	 * @brief Gets the size of the window, in screen coordinates
	 * @details Served from the value the size callback cached, not by asking GLFW: the query is a round-trip into the
	 *			window system (a synchronous request to the X server, on X11) and this is read every frame
	 */
	[[nodiscard]] std::pair<u32, u32> GetWindowSize() const override { return {_width, _height}; }

	/**
	 * @brief The title GLFW shows
	 * @return std::string The window title
	 */
	[[nodiscard]] std::string GetTitle() const override;

	/**
	 * @brief The cursor mode in effect
	 * @return Types::CursorMode The last mode set
	 */
	[[nodiscard]] Types::CursorMode GetCursorMode() const override { return _cursorMode; }

	/**
	 * @brief Gets the size of the drawable, in backing pixels
	 * @details Differs from GetWindowSize by the content scale on a high-DPI display. Cached like it, from the
	 *			framebuffer size callback
	 */
	[[nodiscard]] std::pair<u32, u32> GetFrameSize() const override { return {_frameWidth, _frameHeight}; }

	/**
	 * @brief Gets the ratio between backing pixels and screen coordinates
	 */
	[[nodiscard]] f32 GetContentScale() const override;

	/**
	 * @brief Gets the refresh rate of the monitor the window is on
	 * @return u32 Refresh rate in Hz, or 0 if it cannot be determined
	 * @details Returns the video mode refresh rate of the window's monitor when fullscreen, otherwise the primary monitor.
	 *			Used to drive the frame limiter at the real display rate while VSync is on
	 */
	[[nodiscard]] u32 GetRefreshRate() const override;

	/**
	 * @brief Gets the underlying GLFW window pointer
	 * @return void* Raw pointer to the GLFW window
	 * @details The escape hatch for platform-specific operations this interface does not cover
	 */
	[[nodiscard]] void* GetNativeWindow() const override { return _glfwWindow.get(); }

	/**
	 * @brief Gets the underlying GLFW window pointer, typed
	 */
	[[nodiscard]] GLFWwindow* GetGlfwWindow() const { return _glfwWindow.get(); }

#if CE_RENDER_OPENGL
public:
	/**
	 * @brief Gets the size of the drawable, in backing pixels
	 * @details The same measurement I_Window already exposes as GetFrameSize; named differently on I_OpenGlSurface
	 *			because that is what the swapchain calls it
	 */
	[[nodiscard]] std::pair<u32, u32> GetDrawableSize() const override { return GetFrameSize(); }

	/**
	 * @brief Gets the colour format of the default framebuffer
	 * @details GLFW creates it as 8 bits per channel in RGBA order and offers no way to ask for anything else, so this
	 *			is fixed rather than queried
	 */
	[[nodiscard]] Types::PixelFormat GetColorFormat() const override { return Types::PixelFormat::RGBA8Unorm; }
#endif

private:
	/**
	 * @brief Creates the native window and registers every callback on it
	 */
	void _InitWindow(const GlfwPlatform& platform);

	/**
	 * @brief Destroys the native window, if this object still owns one
	 */
	void _Shutdown();

	/**
	 * @brief Points the native window's GLFW user pointer at this object
	 * @details Called on creation and again after every move: the GLFW C callbacks resolve their GlfwWindow through
	 *			glfwGetWindowUserPointer, so the pointer must always name the object that currently owns the handle
	 */
	void _AdoptNativeWindow();

	/**
	 * @brief Gets the native handle, or null with a warning when the window is not initialized
	 * @details Every call into GLFW has to survive being made on a moved-from window, which holds no handle. Taking the
	 *			source location as a default argument - evaluated at the call site, not here - means the warning names
	 *			the caller, so no call site has to carry a message of its own and none of them can drift out of date
	 */
	[[nodiscard]] GLFWwindow* _Native(const std::source_location& location = std::source_location::current()) const;

	/**
	 * @brief Reads the modifier keys currently held down, in GLFW's mods encoding
	 * @details GLFW reports modifiers only with key and button events, never with cursor motion, so a synthesized drag
	 *			has to ask for them: caching the ones from the last button press would report Shift as up for the whole
	 *			drag if it was pressed after the button went down
	 */
	[[nodiscard]] int _CurrentModifiers() const;

#if CE_RENDER_OPENGL and CE_PLATFORM_MACOS
	/**
	 * @brief Turns the display link pacing on or off, creating the link the first time it is needed
	 * @param enabled True while VSync is on
	 */
	void _SetDisplayPacing(bool enabled);

	/**
	 * @brief Waits for the next display refresh, then until the present slot inside it
	 * @details The slot is _presentSlot of the way into the refresh interval: late enough to miss WindowServer's
	 *			composition at the vsync, early enough to make the next one. When the link stays silent - the window
	 *			is hidden or minimised - it gives up after _displayLinkTimeout and the frame is presented unpaced
	 */
	void _WaitForPresentSlot() const;
#endif

private:
	/**
	 * @brief Registers the GLFW callbacks for keyboard, mouse button, cursor and scroll input
	 */
	void _SetIOEventCallbacks() const;

	/**
	 * @brief Registers the GLFW callbacks for resize, framebuffer resize, close and focus
	 */
	void _SetWindowEventCallbacks() const;

	/**
	 * @brief Seeds the cached sizes from the freshly created window
	 * @details The size callbacks only fire on a change, so the initial values have to be read once by hand
	 */
	void _CacheSizes();

public:
	GlfwWindowEventHandler windowEventHandler;

private:
#if CE_RENDER_OPENGL and CE_PLATFORM_MACOS
	/// Where in the refresh interval a paced frame is presented: 0 is the vsync, 1 the next one
	static constexpr f64 _presentSlot = 0.25;
	/// How long a swap waits for a refresh before presenting unpaced: the link is silent while the window is hidden
	static constexpr std::chrono::milliseconds _displayLinkTimeout{50};
#endif

	GlfwWindowPtr _glfwWindow = nullptr; ///< Smart pointer managing the GLFW window lifetime

	u32 _width = 0;        ///< Cached window width, in screen coordinates
	u32 _height = 0;       ///< Cached window height, in screen coordinates

	u32 _frameWidth = 0;      ///< Cached framebuffer width, in backing pixels
	u32 _frameHeight = 0;      ///< Cached framebuffer height, in backing pixels

	/// @brief Bitmask of the mouse buttons currently held, indexed by GLFW button code.
	/// @details GLFW has no native drag event, so a drag is synthesized when the cursor moves while a button is held.
	///			 A mask rather than an array of bool so the common case - nothing held - costs one comparison
	u8 _pressedMouseButtons = 0;

	Types::CursorMode _cursorMode = Types::CursorMode::Normal; ///< Last mode applied through SetCursorMode

#if CE_RENDER_OPENGL and CE_PLATFORM_MACOS
	std::unique_ptr<Native::ViewDisplayLink> _displayLink; ///< The refreshes of the window's screen; created on first VSync
	bool _displayPacing = false; ///< Whether SwapBuffers waits for the present slot
#endif

#if not CE_PLATFORM_MACOS
	/// @brief Windowed-mode placement saved when entering fullscreen, so ToggleFullScreen can restore it on exit.
	/// @details Only used by the glfwSetWindowMonitor fullscreen path; macOS defers to the native NSWindow fullscreen instead
	int _windowedX = 0;
	int _windowedY = 0;
	int _windowedWidth = 0;
	int _windowedHeight = 0;
#endif
};

}

#endif //CE_CORE_WINDOW_COMMON_GLFWWINDOW_HPP
