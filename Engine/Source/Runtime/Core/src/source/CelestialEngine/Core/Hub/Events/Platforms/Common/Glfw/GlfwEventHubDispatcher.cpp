//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Hub/Events
// File: GlfwEventHubDispatcher.cpp
// Created by: Catalin Chirosca
// Created: 2026-07-14
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/Core/Hub/Events/Platforms/Common/Glfw/GlfwEventHubDispatcher.hpp"

#include "CelestialEngine/Core/Hub/Events/Platforms/Common/Glfw/GlfwKeyCode.hpp"
#include "CelestialEngine/Types/KeyCode/KeyCode.hpp"

#include <GLFW/glfw3.h>

namespace CE::Core {

void GlfwEventHubDispatcher::ReceiveAppTickEvent(const f32 deltaTime) {
	Events::AppTickEvent appTickEvent{deltaTime};
	DispatchAppTickEvent(appTickEvent);
}

void GlfwEventHubDispatcher::ReceiveAppUpdateEvent() {
	Events::AppUpdateEvent appUpdateEvent;
	DispatchAppUpdateEvent(appUpdateEvent);
}

void GlfwEventHubDispatcher::ReceiveAppRenderEvent() {
	Events::AppRenderEvent appRenderEvent;
	DispatchAppRenderEvent(appRenderEvent);
}

void GlfwEventHubDispatcher::ReceiveAppErrorEvent(const int errorCode, const char* description) {
	Events::ErrorEvent appErrorEvent{errorCode, description};
	DispatchAppErrorEvent(appErrorEvent);
}

void GlfwEventHubDispatcher::ReceiveKeyEvent(const int key, const int action, const int, const int) {
	switch (action) {
		case GLFW_PRESS: {
			Events::KeyPressedEvent keyPressedEvent{KeyboardKeyCodeFromGlfw(key), 0};
			DispatchKeyPressedEvent(keyPressedEvent);
			break;
		}
		case GLFW_RELEASE: {
			Events::KeyReleasedEvent keyReleasedEvent{KeyboardKeyCodeFromGlfw(key)};
			DispatchKeyReleasedEvent(keyReleasedEvent);
			break;
		}
		case GLFW_REPEAT: {
			Events::KeyPressedEvent keyPressedEvent{KeyboardKeyCodeFromGlfw(key), 1};
			DispatchKeyPressedEvent(keyPressedEvent);
		}
		default:
			break;
	}
}

void GlfwEventHubDispatcher::ReceiveCharEvent(const unsigned int codepoint) {
	Events::KeyTypedEvent keyTypedEvent{codepoint};
	DispatchKeyTypedEvent(keyTypedEvent);
}

void GlfwEventHubDispatcher::ReceiveMouseButtonEvent(const int button, const int action, const int) {
	switch (action) {
		case GLFW_PRESS: {
			Events::MouseButtonPressedEvent mouseButtonPressedEvent{MouseButtonKeyCodeFromGlfw(button)};
			DispatchMouseButtonPressedEvent(mouseButtonPressedEvent);
			break;
		}
		case GLFW_RELEASE: {
			Events::MouseButtonReleasedEvent mouseButtonReleasedEvent{MouseButtonKeyCodeFromGlfw(button)};
			DispatchMouseButtonReleasedEvent(mouseButtonReleasedEvent);
			break;
		}
		default:
			break;
	}
}

void GlfwEventHubDispatcher::ReceiveMousePositionEvent(const f64 xPos, const f64 yPos) {
	Events::MouseMovedEvent mouseMovedEvent{static_cast<f32>(xPos), static_cast<f32>(yPos)};
	DispatchMouseMovedEvent(mouseMovedEvent);
}

void GlfwEventHubDispatcher::ReceiveMouseDraggedEvent(const int button, const int, const int, const f64 xPos, const f64 yPos) {
	Events::MouseDraggedEvent mouseDraggedEvent{MouseButtonKeyCodeFromGlfw(button), static_cast<f32>(xPos), static_cast<f32>(yPos)};
	DispatchMouseDraggedEvent(mouseDraggedEvent);
}

void GlfwEventHubDispatcher::ReceiveMouseWheelScrollEvent(const f64 xOffset, const f64 yOffset) {
	Events::MouseWheelScrolledEvent mouseWheelScrolledEvent{static_cast<f32>(xOffset), static_cast<f32>(yOffset)};
	DispatchMouseWheelScrolledEvent(mouseWheelScrolledEvent);
}

void GlfwEventHubDispatcher::ReceiveRenderChangeVSyncEvent(const bool state) {
	Events::VSyncEvent VSyncChangeEvent{state};
	DispatchRenderChangeVSyncEvent(VSyncChangeEvent);
}

void GlfwEventHubDispatcher::ReceiveWindowResizeEvent(const int width, const int height) {
	Events::WindowResizeEvent windowResizeEvent{static_cast<unsigned int>(width), static_cast<unsigned int>(height)};
	DispatchWindowResizeEvent(windowResizeEvent);
}

void GlfwEventHubDispatcher::ReceiveWindowCloseEvent() {
	Events::WindowCloseEvent windowCloseEvent;
	DispatchWindowCloseEvent(windowCloseEvent);
}

void GlfwEventHubDispatcher::ReceiveWindowErrorEvent(const int errorCode, const char* description) {
	Events::ErrorEvent errorEvent{errorCode, description};
	DispatchWindowErrorEvent(errorEvent);
}

void GlfwEventHubDispatcher::ReceiveWindowFocusEvent(const int focused) {
	Events::WindowFocusEvent windowFocusEvent{focused == GLFW_TRUE};
	DispatchWindowFocusEvent(windowFocusEvent);
}

void GlfwEventHubDispatcher::ReceiveWindowCursorModeEvent(const Types::CursorMode cursorMode) {
	Events::WindowCursorModeEvent windowCursorModeEvent{cursorMode};
	DispatchWindowCursorModeEvent(windowCursorModeEvent);
}

}
