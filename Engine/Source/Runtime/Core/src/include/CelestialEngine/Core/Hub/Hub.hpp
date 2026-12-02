//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Hub
// File: Hub.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

/**
 * @file Hub.hpp
 * @brief Umbrella header for the Hub sub-module of Core
 * @details One include for everything the event hub is made of: the dispatcher interfaces, the multicast channels
 *			and the per-backend hubs that translate native callbacks into engine events. Backend-specific headers
 *			come along too, each only where its backend is compiled in - CE_RENDER_* for the graphics ones,
 *			CE_WINDOW_* for the window ones, both chosen by CE_RENDER_BACKENDS - the same split
 *			CelestialEngine/Types/Render/Render.hpp makes.
 */

#pragma once

#ifndef CE_CORE_HUB_HUB_HPP
#define CE_CORE_HUB_HUB_HPP

#include "CelestialEngine/Define/Config.hpp"

#include "CelestialEngine/Core/Hub/Events/I_ApplicationEventHubDispatcher.hpp"
#include "CelestialEngine/Core/Hub/Events/I_EventHubDispatcher.hpp"
#include "CelestialEngine/Core/Hub/Events/I_KeyboardEventHubDispatcher.hpp"
#include "CelestialEngine/Core/Hub/Events/I_MouseEventHubDispatcher.hpp"
#include "CelestialEngine/Core/Hub/Events/I_RenderEventHubDispatcher.hpp"
#include "CelestialEngine/Core/Hub/Events/I_WindowEventHubDispatcher.hpp"

#if CE_WINDOW_GLFW
#include "CelestialEngine/Core/Hub/Events/Platforms/Common/Glfw/GlfwEventHubDispatcher.hpp"
#endif

#if CE_WINDOW_COCOA
#include "CelestialEngine/Core/Hub/Events/Platforms/Mac/Cocoa/CocoaEventHubDispatcher.hpp"
#endif

#endif //CE_CORE_HUB_HUB_HPP
