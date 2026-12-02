//
// Module: CelestialEngine/Engine/Source/Runtime/Events
// File: Events.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

/**
 * @file Events.hpp
 * @brief Umbrella header for the Events module
 * @details One include for the event interface, the macros a concrete event is declared with (EventMacros.hpp), and
 *			every concrete event: application, generic (error), keyboard, mouse, render and window.
 */

#pragma once

#ifndef CE_EVENTS_EVENTS_HPP
#define CE_EVENTS_EVENTS_HPP

#include "CelestialEngine/Events/EventMacros.hpp"
#include "CelestialEngine/Events/I_Event.hpp"

#include "CelestialEngine/Events/ApplicationEvent.hpp"
#include "CelestialEngine/Events/GenericEvent.hpp"
#include "CelestialEngine/Events/KeyEvent.hpp"
#include "CelestialEngine/Events/MouseEvent.hpp"
#include "CelestialEngine/Events/RenderEvent.hpp"
#include "CelestialEngine/Events/WindowEvent.hpp"

#endif //CE_EVENTS_EVENTS_HPP
