//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Hub
// File: Hub.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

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
