//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Hub/Events
// File: I_EventHubDispatcher.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_HUB_EVENTS_I_EVENTHUBDISPATCHER_HPP
#define CE_CORE_HUB_EVENTS_I_EVENTHUBDISPATCHER_HPP

#include "CelestialEngine/Core/Hub/Events/I_ApplicationEventHubDispatcher.hpp"
#include "CelestialEngine/Core/Hub/Events/I_KeyboardEventHubDispatcher.hpp"
#include "CelestialEngine/Core/Hub/Events/I_MouseEventHubDispatcher.hpp"
#include "CelestialEngine/Core/Hub/Events/I_RenderEventHubDispatcher.hpp"
#include "CelestialEngine/Core/Hub/Events/I_WindowEventHubDispatcher.hpp"

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Window/WindowProps.hpp"
#include "CelestialEngine/Utility/Delegate/Dispatcher.hpp"


namespace CE::Core {

/**
 * @struct ApplicationEventHub
 * @brief The multicast channels every application lifecycle event is delivered on
 * @details Defined once here rather than per backend: the channels are the engine's own events, so they do not vary
 *			with the windowing library that happens to produce them. It is only the raw callbacks feeding the hub that
 *			are platform-specific, and those stop at the Receive* methods
 */
struct ApplicationEventHub {
	MulticastDispatcher<Events::ErrorEvent&> onErrorMulticastDispatcher;
	MulticastDispatcher<Events::AppRenderEvent&> onRenderMulticastDispatcher;
	MulticastDispatcher<Events::AppTickEvent&> onTickMulticastDispatcher;
	MulticastDispatcher<Events::AppUpdateEvent&> onUpdateMulticastDispatcher;
};

/**
 * @struct KeyboardEventHub
 * @brief The multicast channels every keyboard event is delivered on
 */
struct KeyboardEventHub {
	MulticastDispatcher<Events::KeyPressedEvent&> onPressedMulticastDispatcher;
	MulticastDispatcher<Events::KeyReleasedEvent&> onReleasedMulticastDispatcher;
	MulticastDispatcher<Events::KeyTypedEvent&> onTypedMulticastDispatcher;
};

/**
 * @struct MouseEventHub
 * @brief The multicast channels every mouse event is delivered on
 */
struct MouseEventHub {
	MulticastDispatcher<Events::MouseMovedEvent&> onMovedMulticastDispatcher;
	MulticastDispatcher<Events::MouseButtonPressedEvent&> onButtonPressedMulticastDispatcher;
	MulticastDispatcher<Events::MouseButtonReleasedEvent&> onButtonReleasedMulticastDispatcher;
	MulticastDispatcher<Events::MouseDraggedEvent&> onDraggedMulticastDispatcher;
	MulticastDispatcher<Events::MouseWheelScrolledEvent&> onWheelScrolledMulticastDispatcher;
};

/**
 * @struct WindowEventHub
 * @brief The multicast channels every window event is delivered on
 */
struct WindowEventHub {
	MulticastDispatcher<Events::WindowCloseEvent&> onCloseMulticastDispatcher;
	MulticastDispatcher<Events::ErrorEvent&> onErrorMulticastDispatcher;
	MulticastDispatcher<Events::WindowResizeEvent&> onResizeMulticastDispatcher;
	MulticastDispatcher<Events::WindowFocusEvent&> onFocusMulticastDispatcher; ///< Input state resets held keys on focus loss
	MulticastDispatcher<Events::WindowCursorModeEvent&> onCursorModeMulticastDispatcher; ///< The window applied a new cursor mode
};

/**
 * @struct RenderEventHub
 * @brief The multicast channels every rendering event is delivered on
 * @details The one hub a backend may legitimately extend, because render backends genuinely differ in what they can
 *			report: one may raise a back-buffer resize that another has no equivalent of. A backend that extends it
 *			derives from this struct, so the shared channels stay reachable through the interface
 */
struct RenderEventHub {
	MulticastDispatcher<Events::VSyncEvent&> onChangeVSyncDispatcher;
};

/**
 * @class I_EventHubDispatcher
 * @brief The single root of the event hub, one per application
 * @details The hub is the pivot of the event system: raw platform callbacks arrive at the Receive* methods, are
 *			translated into engine events, and leave through the Dispatch* hooks to every subscriber. The five partial
 *			interfaces it inherits describe those hooks by family; this class exists so there is one type an
 *			application, a layer or the input state can hold instead of five, and so the subscribable channels can be
 *			reached without naming a backend.
 *
 *			That last part is what the accessors buy. Before them the channels lived in structs called
 *			mouseEventHub and mouseEventHub - identical in every member, different only in name - so every
 *			subscriber had to be written twice for what was the same code. The structs are now declared once above and
 *			handed out through GetMouseEventHub and friends, which is what lets a single Application subscribe on any
 *			backend
 */
// The bases are not pure interfaces on purpose: each one owns the dispatchers of its channel, see above
class CE_CORE_API I_EventHubDispatcher: // NOLINT(misc-multiple-inheritance)
										public I_ApplicationEventHubDispatcher,
										public I_KeyboardEventHubDispatcher,
										public I_MouseEventHubDispatcher,
										public I_RenderEventHubDispatcher,
										public I_WindowEventHubDispatcher {
public:
	~I_EventHubDispatcher() override = default;

public:
	/**
	 * @brief Creates the event hub fed by the given windowing backend
	 * @param windowApi Which backend's raw callbacks will feed the hub
	 * @return std::unique_ptr<I_EventHubDispatcher> The hub, with no subscribers yet
	 * @details Only the Receive* half varies with the backend, so this is the one place that has to know which one is
	 *			in use; everything downstream of the hub is written against this interface
	 */
	[[nodiscard]] static std::unique_ptr<I_EventHubDispatcher> MakeEventHubDispatcher(Types::WindowApi windowApi);

public:
	// Every one of these forwards its event to the matching channel and does nothing else, which is why they are
	// implemented here instead of being overridden per backend: the channels are reached through the accessors below,
	// so the body no longer needs to name a concrete hub. What genuinely differs between backends is the Receive* half
	// - the translation from raw platform callbacks - and that stays in the concrete classes

	/**
	 * @brief Delivers an error the application reports to the subscribers of the application hub's channel
	 * @param appErrorEvent The event; a subscriber may consume it
	 */
	void DispatchAppErrorEvent(Events::ErrorEvent& appErrorEvent) override;
	/**
	 * @brief Delivers the render event, fired inside the ImGui frame, to the subscribers of the application hub's channel
	 * @param appRenderEvent The event; a subscriber may consume it
	 */
	void DispatchAppRenderEvent(Events::AppRenderEvent& appRenderEvent) override;
	/**
	 * @brief Delivers the tick event, which carries the frame delta, to the subscribers of the application hub's channel
	 * @param appTickEvent The event; a subscriber may consume it
	 */
	void DispatchAppTickEvent(Events::AppTickEvent& appTickEvent) override;
	/**
	 * @brief Delivers the update event to the subscribers of the application hub's channel
	 * @param appUpdateEvent The event; a subscriber may consume it
	 */
	void DispatchAppUpdateEvent(Events::AppUpdateEvent& appUpdateEvent) override;

	/**
	 * @brief Delivers a key press to the subscribers of the keyboard hub's channel
	 * @param keyPressedEvent The event; a subscriber may consume it
	 */
	void DispatchKeyPressedEvent(Events::KeyPressedEvent& keyPressedEvent) override;
	/**
	 * @brief Delivers a key release to the subscribers of the keyboard hub's channel
	 * @param keyReleasedEvent The event; a subscriber may consume it
	 */
	void DispatchKeyReleasedEvent(Events::KeyReleasedEvent& keyReleasedEvent) override;
	/**
	 * @brief Delivers a typed character to the subscribers of the keyboard hub's channel
	 * @param keyTypedEvent The event; a subscriber may consume it
	 */
	void DispatchKeyTypedEvent(Events::KeyTypedEvent& keyTypedEvent) override;

	/**
	 * @brief Delivers a mouse move to the subscribers of the mouse hub's channel
	 * @param mouseMovedEvent The event; a subscriber may consume it
	 */
	void DispatchMouseMovedEvent(Events::MouseMovedEvent& mouseMovedEvent) override;
	/**
	 * @brief Delivers a mouse button press to the subscribers of the mouse hub's channel
	 * @param mouseButtonPressedEvent The event; a subscriber may consume it
	 */
	void DispatchMouseButtonPressedEvent(Events::MouseButtonPressedEvent& mouseButtonPressedEvent) override;
	/**
	 * @brief Delivers a mouse button release to the subscribers of the mouse hub's channel
	 * @param mouseButtonReleasedEvent The event; a subscriber may consume it
	 */
	void DispatchMouseButtonReleasedEvent(Events::MouseButtonReleasedEvent& mouseButtonReleasedEvent) override;
	/**
	 * @brief Delivers a mouse drag to the subscribers of the mouse hub's channel
	 * @param mouseDraggedEvent The event; a subscriber may consume it
	 */
	void DispatchMouseDraggedEvent(Events::MouseDraggedEvent& mouseDraggedEvent) override;
	/**
	 * @brief Delivers a wheel scroll to the subscribers of the mouse hub's channel
	 * @param mouseWheelScrolledEvent The event; a subscriber may consume it
	 */
	void DispatchMouseWheelScrolledEvent(Events::MouseWheelScrolledEvent& mouseWheelScrolledEvent) override;

	/**
	 * @brief Delivers a window resize to the subscribers of the window hub's channel
	 * @param windowResizeEvent The event; a subscriber may consume it
	 */
	void DispatchWindowResizeEvent(Events::WindowResizeEvent& windowResizeEvent) override;
	/**
	 * @brief Delivers a window close request to the subscribers of the window hub's channel
	 * @param windowCloseEvent The event; a subscriber may consume it
	 */
	void DispatchWindowCloseEvent(Events::WindowCloseEvent& windowCloseEvent) override;
	/**
	 * @brief Delivers an error the window reports to the subscribers of the window hub's channel
	 * @param windowErrorEvent The event; a subscriber may consume it
	 */
	void DispatchWindowErrorEvent(Events::ErrorEvent& windowErrorEvent) override;
	/**
	 * @brief Delivers a focus change to the subscribers of the window hub's channel
	 * @param windowFocusEvent The event; a subscriber may consume it
	 */
	void DispatchWindowFocusEvent(Events::WindowFocusEvent& windowFocusEvent) override;
	/**
	 * @brief Delivers a cursor mode change to the subscribers of the window hub's channel
	 * @param windowCursorModeEvent The event; a subscriber may consume it
	 */
	void DispatchWindowCursorModeEvent(Events::WindowCursorModeEvent& windowCursorModeEvent) override;

	/**
	 * @brief Delivers a VSync change to the subscribers of the render hub's channel
	 * @param vSyncChangeEvent The event; a subscriber may consume it
	 */
	void DispatchRenderChangeVSyncEvent(Events::VSyncEvent& vSyncChangeEvent) override;

public:
	/**
	 * @brief Gets the channels the application lifecycle events are delivered on
	 */
	[[nodiscard]] virtual ApplicationEventHub& GetApplicationEventHub() = 0;
	/**
	 * @brief Gets the channels the application lifecycle events are delivered on, read-only
	 */
	[[nodiscard]] virtual const ApplicationEventHub& GetApplicationEventHub() const = 0;

	/**
	 * @brief Gets the channels the keyboard events are delivered on
	 */
	[[nodiscard]] virtual KeyboardEventHub& GetKeyboardEventHub() = 0;
	/**
	 * @brief Gets the channels the keyboard events are delivered on, read-only
	 */
	[[nodiscard]] virtual const KeyboardEventHub& GetKeyboardEventHub() const = 0;

	/**
	 * @brief Gets the channels the mouse events are delivered on
	 */
	[[nodiscard]] virtual MouseEventHub& GetMouseEventHub() = 0;
	/**
	 * @brief Gets the channels the mouse events are delivered on, read-only
	 */
	[[nodiscard]] virtual const MouseEventHub& GetMouseEventHub() const = 0;

	/**
	 * @brief Gets the channels the window events are delivered on
	 */
	[[nodiscard]] virtual WindowEventHub& GetWindowEventHub() = 0;
	/**
	 * @brief Gets the channels the window events are delivered on, read-only
	 */
	[[nodiscard]] virtual const WindowEventHub& GetWindowEventHub() const = 0;

	/**
	 * @brief Gets the channels the rendering events are delivered on
	 * @details Handed out as the shared struct even when the backend holds an extended one, so a subscriber that wants
	 *			a backend-specific channel has to reach for the concrete hub and say so
	 */
	[[nodiscard]] virtual RenderEventHub& GetRenderEventHub() = 0;
	/**
	 * @brief Gets the channels the rendering events are delivered on, read-only
	 */
	[[nodiscard]] virtual const RenderEventHub& GetRenderEventHub() const = 0;

public:
	/**
	 * @brief Gets which windowing backend feeds this hub
	 * @details Lets a subscriber that needs a backend-specific channel assert before downcasting, rather than guessing
	 */
	[[nodiscard]] virtual Types::WindowApi GetWindowApi() const = 0;
};

template <Types::WindowApi Api>
class I_EventHubDispatcherBase: public I_EventHubDispatcher {
public:
	/**
	 * @brief Gets which windowing backend feeds this hub: the one the class was instantiated for
	 * @return Types::WindowApi Api
	 */
	[[nodiscard]] Types::WindowApi GetWindowApi() const override { return Api; }
};

}

#endif //CE_CORE_HUB_EVENTS_I_EVENTHUBDISPATCHER_HPP
