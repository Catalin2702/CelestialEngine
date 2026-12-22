//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Window/Platforms/Common/Glfw
// File: GlfwWindow.cpp
// Created by: Catalin Chirosca
// Created: 2026-02-17
// Updated by: Catalin Chirosca
// Updated: 2026-12-22
//

#include "CelestialEngine/Core/Window/Platforms/Common/Glfw/GlfwWindow.hpp"

#include "CelestialEngine/Core/Config/Config.hpp"
#include "CelestialEngine/Core/Hub/Events/Platforms/Common/Glfw/GlfwEventHubDispatcher.hpp"
#include "CelestialEngine/Tools/Tools.hpp"
#include "CelestialEngine/Types/Window/WindowProps.hpp"
#include "CelestialEngine/Utility/Utility.hpp"

#if CE_RENDER_OPENGL
#include <glad/glad.h>
#endif

#include <GLFW/glfw3.h>

// On macOS GLFW hosts a real NSWindow, so fullscreen defers to the native (Spaces) toggleFullScreen instead of GLFW's
// exclusive monitor fullscreen (which hides the title-bar controls)
#if CE_PLATFORM_MACOS
	#define GLFW_EXPOSE_NATIVE_COCOA
	#include "CelestialEngine/Native/Platforms/Apple/MetalCpp/AppKit/NsWindowColorSpace.hpp"
	#include "CelestialEngine/Native/Platforms/Apple/QuartzCore/ViewDisplayLink.hpp"

	#include <GLFW/glfw3native.h>

	#include <AppKit/AppKit.hpp>
#endif

#include <stdexcept>
#include <string>
#include <thread>
#include <utility>


namespace CE::Core {

void GlfwWindowEventHandler::DispatchResizeEvent(const int width, const int height) const {
	windowStateEvents.onResizeDispatcher.Dispatch(width, height);
}

void GlfwWindowEventHandler::DispatchFramebufferResizeEvent(const int width, const int height) const {
	windowStateEvents.onFramebufferResizeDispatcher.Dispatch(width, height);
}

void GlfwWindowEventHandler::DispatchCloseEvent() const {
	windowStateEvents.onCloseDispatcher.Dispatch();
}

void GlfwWindowEventHandler::DispatchFocusEvent(const int focused) const {
	windowStateEvents.onFocusDispatcher.Dispatch(focused);
}

void GlfwWindowEventHandler::DispatchCursorModeEvent(const Types::CursorMode cursorMode) const {
	windowStateEvents.onCursorModeDispatcher.Dispatch(cursorMode);
}

void GlfwWindowEventHandler::DispatchKeyEvent(const int key, const int action, const int scancode, const int mods) const {
	keyboardEvents.onKeyDispatcher.Dispatch(key, action, scancode, mods);
}

void GlfwWindowEventHandler::DispatchCharEvent(const unsigned int codepoint) const {
	keyboardEvents.onCharDispatcher.Dispatch(codepoint);
}

void GlfwWindowEventHandler::DispatchMouseButtonEvent(const int button, const int action, const int mods) const {
	mouseEvents.onMouseButtonDispatcher.Dispatch(button, action, mods);
}

void GlfwWindowEventHandler::DispatchMousePositionEvent(const f64 xPos, const f64 yPos) const {
	mouseEvents.onMousePositionDispatcher.Dispatch(xPos, yPos);
}

void GlfwWindowEventHandler::DispatchMouseDraggedEvent(const int button, const int action, const int mods, const f64 xPos, const f64 yPos) const {
	mouseEvents.onMouseDraggedDispatcher.Dispatch(button, action, mods, xPos, yPos);
}

void GlfwWindowEventHandler::DispatchMouseWheelScrollEvent(const f64 xOffset, const f64 yOffset) const {
	mouseEvents.onMouseWheelScrollDispatcher.Dispatch(xOffset, yOffset);
}

namespace {

/**
 * @brief Recovers the GlfwWindow that owns a native handle
 * @details Every GLFW C callback receives the native handle and nothing else; the owning object is found through the
 *			user pointer installed by _AdoptNativeWindow. Null once that owner has been destroyed
 */
GlfwWindow* WindowFrom(GLFWwindow* window) {
	return static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
}

}

GlfwWindow::GlfwWindow(const GlfwPlatform& platform) {
	_InitWindow(platform);

	_SetIOEventCallbacks();
	_SetWindowEventCallbacks();
}

GlfwWindow::GlfwWindow(GlfwWindow&& other) noexcept:
	windowEventHandler(other.windowEventHandler),
	_glfwWindow(std::move(other._glfwWindow)),
	_width(other._width),
	_height(other._height),
	_frameWidth(other._frameWidth),
	_frameHeight(other._frameHeight),
	_pressedMouseButtons(other._pressedMouseButtons),
	_cursorMode(other._cursorMode)

#if CE_RENDER_OPENGL and CE_PLATFORM_MACOS
	,
	_displayLink(std::move(other._displayLink)),
	_displayPacing(other._displayPacing)

#elif not CE_PLATFORM_MACOS
	,
	_windowedX(other._windowedX),
	_windowedY(other._windowedY),
	_windowedWidth(other._windowedWidth),
	_windowedHeight(other._windowedHeight)

#endif
{
	_AdoptNativeWindow();
}

GlfwWindow::~GlfwWindow() {
	_Shutdown();
}

GlfwWindow& GlfwWindow::operator = (GlfwWindow&& other) noexcept {
	if (this == &other) [[unlikely]]
		return *this;

	// Release the window this object currently owns before taking over other's, otherwise that handle would leak
	_Shutdown();

	windowEventHandler = other.windowEventHandler;
	_glfwWindow = std::move(other._glfwWindow);
	_width = other._width;
	_height = other._height;
	_frameWidth = other._frameWidth;
	_frameHeight = other._frameHeight;
	_pressedMouseButtons = other._pressedMouseButtons;
	_cursorMode = other._cursorMode;

#if CE_RENDER_OPENGL and CE_PLATFORM_MACOS

	_displayLink = std::move(other._displayLink);
	_displayPacing = other._displayPacing;

#elif not CE_PLATFORM_MACOS

	_windowedX = other._windowedX;
	_windowedY = other._windowedY;
	_windowedWidth = other._windowedWidth;
	_windowedHeight = other._windowedHeight;

#endif

	_AdoptNativeWindow();

	return *this;
}

void GlfwWindow::Show() {
	if (auto const window = _Native()) [[likely]]
		glfwShowWindow(window);
}

void GlfwWindow::ConnectToEventHub(I_EventHubDispatcher& eventHub) {
	// See GlfwPlatform::ConnectToEventHub: the Receive* methods take GLFW's own argument shapes, so they are reachable
	// only from the concrete hub
	auto const hub = dynamic_cast<GlfwEventHubDispatcher*>(&eventHub);
	if (not hub) [[unlikely]] {
		constexpr auto error = "GlfwWindow::ConnectToEventHub: a GLFW window needs a GLFW event hub!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	using Hub = GlfwEventHubDispatcher;
	auto& [windowStateEvents, keyboardEvents, mouseEvents] = windowEventHandler;

	windowStateEvents.onCloseDispatcher.Bind(EventDelegate<>::FromMethod<Hub, &Hub::ReceiveWindowCloseEvent>(hub));
	windowStateEvents.onFocusDispatcher.Bind(EventDelegate<int>::FromMethod<Hub, &Hub::ReceiveWindowFocusEvent>(hub));
	windowStateEvents.onCursorModeDispatcher.Bind(EventDelegate<Types::CursorMode>::FromMethod<Hub, &Hub::ReceiveWindowCursorModeEvent>(hub));

	// The hub's resize event carries the drawable size, not the window size, because that is what the renderer and
	// ImGui measure in - so it is the framebuffer callback that feeds it, not the window one
	windowStateEvents.onFramebufferResizeDispatcher.Bind(EventDelegate<int, int>::FromMethod<Hub, &Hub::ReceiveWindowResizeEvent>(hub));

	keyboardEvents.onKeyDispatcher.Bind(EventDelegate<int, int, int, int>::FromMethod<Hub, &Hub::ReceiveKeyEvent>(hub));
	keyboardEvents.onCharDispatcher.Bind(EventDelegate<unsigned int>::FromMethod<Hub, &Hub::ReceiveCharEvent>(hub));

	mouseEvents.onMouseButtonDispatcher.Bind(EventDelegate<int, int, int>::FromMethod<Hub, &Hub::ReceiveMouseButtonEvent>(hub));
	mouseEvents.onMousePositionDispatcher.Bind(EventDelegate<f64, f64>::FromMethod<Hub, &Hub::ReceiveMousePositionEvent>(hub));
	mouseEvents.onMouseDraggedDispatcher.Bind(EventDelegate<int, int, int, f64, f64>::FromMethod<Hub, &Hub::ReceiveMouseDraggedEvent>(hub));
	mouseEvents.onMouseWheelScrollDispatcher.Bind(EventDelegate<f64, f64>::FromMethod<Hub, &Hub::ReceiveMouseWheelScrollEvent>(hub));
}

void GlfwWindow::Miniaturize() {
	if (auto const window = _Native()) [[likely]]
		glfwIconifyWindow(window);
}

void GlfwWindow::Deminiaturize() {
	if (auto const window = _Native()) [[likely]]
		glfwRestoreWindow(window);
}

void GlfwWindow::ToggleFullScreen() {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return;

#if CE_PLATFORM_MACOS
	// GLFW hosts a real NSWindow on macOS: use the native (Spaces) fullscreen so the transition animates and keeps the
	// title-bar controls, instead of the exclusive glfwSetWindowMonitor fullscreen that covers them and hides the traffic lights
	auto const nsWindow = reinterpret_cast<NS::Window*>(glfwGetCocoaWindow(window));
	if (not nsWindow) [[unlikely]] {
		CE_CORE_WARN("GlfwWindow::ToggleFullScreen: Cannot toggle fullscreen because the native Cocoa window is unavailable");
		return;
	}

	// Opt the window into native fullscreen so toggleFullScreen animates into its own Space
	nsWindow->setCollectionBehavior(nsWindow->collectionBehavior() | NS::WindowCollectionBehaviorFullScreenPrimary);
	nsWindow->toggleFullScreen(nullptr);
#else
	// Already fullscreen (the window is attached to a monitor): restore the saved windowed placement
	if (glfwGetWindowMonitor(window)) {
		glfwSetWindowMonitor(window, nullptr, _windowedX, _windowedY, _windowedWidth, _windowedHeight, GLFW_DONT_CARE);
		return;
	}

	// Going fullscreen: remember the current windowed placement so it can be restored on the next toggle
	glfwGetWindowPos(window, &_windowedX, &_windowedY);
	glfwGetWindowSize(window, &_windowedWidth, &_windowedHeight);

	const auto monitor = glfwGetPrimaryMonitor();
	if (not monitor) [[unlikely]] {
		CE_CORE_WARN("GlfwWindow::ToggleFullScreen: Cannot enter fullscreen because no monitor is available");
		return;
	}

	const auto mode = glfwGetVideoMode(monitor);
	if (not mode) [[unlikely]] {
		CE_CORE_WARN("GlfwWindow::ToggleFullScreen: Cannot enter fullscreen because the monitor video mode is unavailable");
		return;
	}

	glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
#endif
}

#if CE_RENDER_OPENGL
void GlfwWindow::MakeContextCurrent() {
	if (auto const window = _Native()) [[likely]]
		glfwMakeContextCurrent(window);
}

void GlfwWindow::SwapBuffers() {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return;

#if CE_PLATFORM_MACOS
	if (_displayPacing)
		_WaitForPresentSlot();
#endif

	glfwSwapBuffers(window);
}
#endif

void GlfwWindow::SetWindowSize(const u32 width, const u32 height) {
	if (auto const window = _Native()) [[likely]]
		glfwSetWindowSize(window, static_cast<int>(width), static_cast<int>(height));
}

void GlfwWindow::SetTitle(const std::string_view title) {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return;

	// glfwSetWindowTitle takes a C string, and a string_view carries no terminator of its own
	const std::string terminated(title);
	glfwSetWindowTitle(window, terminated.c_str());
}

void GlfwWindow::SetCursorMode(const Types::CursorMode cursorMode) {
	// The same guard CocoaWindow needs for its reference-counted hide: here it only keeps the event from repeating
	if (cursorMode == _cursorMode)
		return;

	if (cursorMode == Types::CursorMode::Unknown) [[unlikely]] {
		CE_CORE_WARN("GlfwWindow::SetCursorMode: Unknown cursor mode set.");
		return;
	}

	auto const window = _Native();
	if (not window) [[unlikely]]
		return;

	_cursorMode = cursorMode;
	const bool captured = _cursorMode == Types::CursorMode::Captured;

	// GLFW_CURSOR_DISABLED is the captured mode exactly: the cursor is hidden and held in the window, and the position
	// callback keeps reporting a virtual position that grows past the screen edge. GLFW also lets go of it on focus
	// loss and takes it back on focus gain by itself
	glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);

	// Raw motion skips the OS pointer acceleration, which is what a camera wants. GLFW offers it on Windows and X11
	// only; on macOS the call is skipped and the accelerated motion is used
	if (glfwRawMouseMotionSupported())
		glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);

	// Raised after the mode is applied, so subscribers learn what took effect rather than what was asked
	windowEventHandler.DispatchCursorModeEvent(_cursorMode);
}

#if CE_RENDER_OPENGL
void GlfwWindow::SetSwapInterval(const i32 interval) {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return;

	glfwMakeContextCurrent(window);

#if CE_PLATFORM_MACOS
	// The context's VSync (NSOpenGLContextParameterSwapInterval) releases each flush right at the refresh, the moment
	// WindowServer composes the screen: the frame races the composition, and on a 120 Hz display one in three loses
	// and is replaced before it is shown.
	// The display link presents later in the interval instead, and the context must not wait on top of it - a CADisplayLink
	// on the view also turns the context's own wait off
	glfwSwapInterval(0);
	_SetDisplayPacing(interval != 0);
#else
	glfwSwapInterval(interval);
#endif
}
#endif

std::string GlfwWindow::GetTitle() const {
	auto const window = _Native();
	if (not window) [[unlikely]] {
		return "";
	}

	return glfwGetWindowTitle(window);
}

f32 GlfwWindow::GetContentScale() const {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return 1.0f;

	f32 xScale = 1.0f;
	f32 yScale = 1.0f;
	glfwGetWindowContentScale(window, &xScale, &yScale);

	// The two axes only differ on configurations the engine does not target, and every caller wants a single factor
	return xScale;
}

u32 GlfwWindow::GetRefreshRate() const {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return 0;

	// When fullscreen the window owns a monitor; otherwise fall back to the primary monitor
	auto* monitor = glfwGetWindowMonitor(window);
	if (not monitor) [[unlikely]]
		monitor = glfwGetPrimaryMonitor();
	if (not monitor) [[unlikely]]
		return 0;

	auto const mode = glfwGetVideoMode(monitor);
	return mode ? static_cast<u32>(mode->refreshRate) : 0;
}

void GlfwWindow::_InitWindow(const GlfwPlatform& platform) {
	const auto windowProps = Core::Config::GetWindowProps();

	platform.ApplyWindowHints(windowProps.graphicsApi);

	_glfwWindow.reset(glfwCreateWindow(
		static_cast<int>(windowProps.width),
		static_cast<int>(windowProps.height),
		windowProps.title.c_str(),
		nullptr,
		nullptr));

	if (not _glfwWindow) [[unlikely]] {
		constexpr auto error = "GlfwWindow::_InitWindow: Failed to create GLFW window!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	_AdoptNativeWindow();
	_CacheSizes();

#if CE_PLATFORM_MACOS
	// The renderer writes sRGB pixels; without this macOS sends them to the display as they are, and the same color
	// comes out more saturated on a wide-gamut panel than it does through the Cocoa window, whose layer is tagged
	if (auto const nsWindow = reinterpret_cast<NS::Window*>(glfwGetCocoaWindow(_glfwWindow.get()))) [[likely]]
		Native::SetSrgbColorSpace(*nsWindow);
#endif

	// OpenGL has no entry points until a context is current and the loader has resolved them, and both are per-context
	// facts the window owns - GLFW documents this exact sequence right after glfwCreateWindow. Every gl* call in the
	// engine, including the first one the device makes, dereferences a pointer that does not exist until this runs.
	// The other backends create no context at all (GLFW_NO_API), so there is nothing to make current or resolve
#if CE_RENDER_OPENGL
	if (windowProps.graphicsApi == Types::GraphicsApi::OpenGL) {
		glfwMakeContextCurrent(_glfwWindow.get());

		if (not gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) [[unlikely]] {
			constexpr auto error = "GlfwWindow::_InitWindow: Could not load the OpenGL function pointers!";
			CE_CORE_ERROR(error);
			throw std::runtime_error(error);
		}
	}
#endif
}

void GlfwWindow::_Shutdown() {

#if CE_RENDER_OPENGL and CE_PLATFORM_MACOS
	// Before the window: the link belongs to the window's view
	_displayLink.reset();
	_displayPacing = false;
#endif

	_glfwWindow.reset();
}

void GlfwWindow::_AdoptNativeWindow() {
	if (not _glfwWindow) [[unlikely]]
		return;

	glfwSetWindowUserPointer(_glfwWindow.get(), this);
}

GLFWwindow* GlfwWindow::_Native(const std::source_location& location) const {
	if (not _glfwWindow) [[unlikely]] {
		CE_CORE_WARN("GlfwWindow::{}: the window is not initialized.", location.function_name());
		return nullptr;
	}

	return _glfwWindow.get();
}

int GlfwWindow::_CurrentModifiers() const {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return 0;

	const auto held = [window](const int leftKey, const int rightKey) {
		return glfwGetKey(window, leftKey) == GLFW_PRESS or glfwGetKey(window, rightKey) == GLFW_PRESS;
	};

	int modifiers = 0;
	if (held(GLFW_KEY_LEFT_SHIFT, GLFW_KEY_RIGHT_SHIFT))
		modifiers |= GLFW_MOD_SHIFT;
	if (held(GLFW_KEY_LEFT_CONTROL, GLFW_KEY_RIGHT_CONTROL))
		modifiers |= GLFW_MOD_CONTROL;
	if (held(GLFW_KEY_LEFT_ALT, GLFW_KEY_RIGHT_ALT))
		modifiers |= GLFW_MOD_ALT;
	if (held(GLFW_KEY_LEFT_SUPER, GLFW_KEY_RIGHT_SUPER))
		modifiers |= GLFW_MOD_SUPER;

	// GLFW only reports the lock keys when GLFW_LOCK_KEY_MODS is enabled, which it is not, so they are left out here too
	return modifiers;
}

#if CE_RENDER_OPENGL and CE_PLATFORM_MACOS

void GlfwWindow::_SetDisplayPacing(bool enabled) {
	_displayPacing = enabled;

	if (_displayLink) {
		_displayLink->SetPaused(not enabled);
		return;
	}

	if (not enabled)
		return;

	auto const window = _Native();
	if (not window) [[unlikely]]
		return;

	auto const view = static_cast<NS::View*>(glfwGetCocoaView(window));
	_displayLink = std::make_unique<Native::ViewDisplayLink>(*view);
}

void GlfwWindow::_WaitForPresentSlot() const {
	const auto frame = _displayLink->WaitForNextFrame(_displayLinkTimeout);
	if (not frame) [[unlikely]]
		return;

	// A late frame - one whose refresh had already ticked and passed its slot when the work ended - is presented at
	// once: waiting for the next slot would cost a whole refresh to save one that is late already
	// ReSharper disable once CppTooWideScopeInitStatement
	const auto wait = Native::TimeIntoFrame(*frame, _presentSlot) - Native::ViewDisplayLink::Now();
	if (wait > 0.0_f64)
		std::this_thread::sleep_for(std::chrono::duration<f64>{wait});
}

#endif

void GlfwWindow::_SetIOEventCallbacks() const {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return;

	glfwSetKeyCallback(window, [](GLFWwindow* nativeWindow, const int key, const int scancode, const int action, const int mods) {
		if (auto const self = WindowFrom(nativeWindow)) [[likely]]
			self->windowEventHandler.DispatchKeyEvent(key, action, scancode, mods);
	});

	glfwSetCharCallback(window, [](GLFWwindow* nativeWindow, const unsigned int codepoint) {
		if (auto const self = WindowFrom(nativeWindow)) [[likely]]
			self->windowEventHandler.DispatchCharEvent(codepoint);
	});

	glfwSetMouseButtonCallback(window, [](GLFWwindow* nativeWindow, const int button, const int action, const int mods) {
		auto const self = WindowFrom(nativeWindow);
		if (not self) [[unlikely]]
			return;

		// GLFW has no native drag event, so the held buttons are tracked here to synthesize one on cursor motion
		if (button >= 0 and button < 8) {
			const auto mask = static_cast<u8>(1u << button);
			self->_pressedMouseButtons = action == GLFW_PRESS
				? static_cast<u8>(self->_pressedMouseButtons | mask)
				: static_cast<u8>(self->_pressedMouseButtons & ~mask);
		}

		self->windowEventHandler.DispatchMouseButtonEvent(button, action, mods);
	});

	glfwSetCursorPosCallback(window, [](GLFWwindow* nativeWindow, const f64 xPos, const f64 yPos) {
		auto const self = WindowFrom(nativeWindow);
		if (not self) [[unlikely]]
			return;

		self->windowEventHandler.DispatchMousePositionEvent(xPos, yPos);

		// Nothing held: no drag to synthesize, which is every plain cursor move
		if (self->_pressedMouseButtons == 0) [[likely]]
			return;

		const auto modifiers = self->_CurrentModifiers();
		for (int button = 0; button < 8; ++button) {
			if (self->_pressedMouseButtons & static_cast<u8>(1u << button))
				self->windowEventHandler.DispatchMouseDraggedEvent(button, GLFW_PRESS, modifiers, xPos, yPos);
		}
	});

	glfwSetScrollCallback(window, [](GLFWwindow* nativeWindow, const f64 xOffset, const f64 yOffset) {
		if (auto const self = WindowFrom(nativeWindow)) [[likely]]
			self->windowEventHandler.DispatchMouseWheelScrollEvent(xOffset, yOffset);
	});
}

void GlfwWindow::_SetWindowEventCallbacks() const {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return;

	glfwSetWindowSizeCallback(window, [](GLFWwindow* nativeWindow, const int width, const int height) {
		auto const self = WindowFrom(nativeWindow);
		if (not self) [[unlikely]]
			return;

		// Refresh the cache rather than calling back into GLFW: the window already has this size, it is why the
		// callback fired
		self->_width = static_cast<u32>(width);
		self->_height = static_cast<u32>(height);

		self->windowEventHandler.DispatchResizeEvent(width, height);
	});

	// The framebuffer has a callback of its own because it can change without the window size changing - dragging the
	// window onto a display with a different scale factor resizes the drawable and nothing else
	glfwSetFramebufferSizeCallback(window, [](GLFWwindow* nativeWindow, const int width, const int height) {
		if (auto const self = WindowFrom(nativeWindow)) [[likely]] {
			self->_frameWidth = static_cast<u32>(width);
			self->_frameHeight = static_cast<u32>(height);

			self->windowEventHandler.DispatchFramebufferResizeEvent(width, height);
		}
	});

	glfwSetWindowCloseCallback(window, [](GLFWwindow* nativeWindow) {
		if (auto const self = WindowFrom(nativeWindow)) [[likely]]
			self->windowEventHandler.DispatchCloseEvent();
	});

	glfwSetWindowFocusCallback(window, [](GLFWwindow* nativeWindow, const int focused) {
		if (auto const self = WindowFrom(nativeWindow)) [[likely]]
			self->windowEventHandler.DispatchFocusEvent(focused);
	});
}

void GlfwWindow::_CacheSizes() {
	auto const window = _Native();
	if (not window) [[unlikely]]
		return;

	int width = 0;
	int height = 0;

	glfwGetWindowSize(window, &width, &height);
	_width = static_cast<u32>(width);
	_height = static_cast<u32>(height);

	glfwGetFramebufferSize(window, &width, &height);
	_frameWidth = static_cast<u32>(width);
	_frameHeight = static_cast<u32>(height);
}

}
