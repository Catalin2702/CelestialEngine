//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Hub/Events
// File: I_WindowEventHubDispatcher.hpp
// Created by: Catalin Chirosca
// Created: 2026-07-14
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#pragma once

#ifndef CE_CORE_HUB_EVENTS_I_WINDOWEVENTHUBDISPATCHER_HPP
#define CE_CORE_HUB_EVENTS_I_WINDOWEVENTHUBDISPATCHER_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"

#include "CelestialEngine/Events/Events.hpp"


namespace CE::Core {

/**
 * @class I_WindowEventHubDispatcher
 * @brief Interface for the hub side that multicasts window events
 * @details Implemented by the platform event hub dispatchers. Each Dispatch* hook forwards a window event
 *			(resize/close/error/focus/cursor mode) to every subscriber of the matching multicast dispatcher. Defaults are no-ops so an
 *			implementation only overrides the events it actually routes.
 */
class CE_CORE_API I_WindowEventHubDispatcher {
public:
	virtual ~I_WindowEventHubDispatcher() = default;

public:
	/**
	 * @brief Hook multicasting the window resize event to the hub subscribers (no-op by default)
	 */
	virtual void DispatchWindowResizeEvent(Events::WindowResizeEvent&) {}
	/**
	 * @brief Hook multicasting the window close event to the hub subscribers (no-op by default)
	 */
	virtual void DispatchWindowCloseEvent(Events::WindowCloseEvent&) {}
	/**
	 * @brief Hook multicasting the window error event to the hub subscribers (no-op by default)
	 */
	virtual void DispatchWindowErrorEvent(Events::ErrorEvent&) {}
	/**
	 * @brief Hook multicasting the window focus event to the hub subscribers (no-op by default)
	 */
	virtual void DispatchWindowFocusEvent(Events::WindowFocusEvent&) {}
	/**
	 * @brief Hook multicasting the window cursor mode event to the hub subscribers (no-op by default)
	 */
	virtual void DispatchWindowCursorModeEvent(Events::WindowCursorModeEvent&) {}
};

}

#endif //CE_CORE_HUB_EVENTS_I_WINDOWEVENTHUBDISPATCHER_HPP
