//
// Module: CelestialEngine/Engine/Source/Runtime/Core
// File: Core.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

/**
 * @file Core.hpp
 * @brief Umbrella header for the Core module
 * @details One include for the whole of Core, through the umbrella of each sub-module.
 *
 *			Application and Input have no umbrella of their own: Application/Application.hpp is the only header there,
 *			and Input/Input.hpp already includes the input state and KeyShortcut. CMD and Config are listed directly too.
 *			Layers/ImGui/ImGuiHelpers.hpp is left out on purpose: it includes imgui.h, and this header reaches every
 *			client. The ImGui layers include it directly.
 */

#pragma once

#ifndef CE_CORE_CORE_HPP
#define CE_CORE_CORE_HPP

#include "CelestialEngine/Core/Application/Application.hpp"
#include "CelestialEngine/Core/Application/ApplicationSpecification.hpp"
#include "CelestialEngine/Core/Application/I_ApplicationClient.hpp"

#include "CelestialEngine/Core/CMD/CommandLine.hpp"
#include "CelestialEngine/Core/CMD/Window.hpp"

#include "CelestialEngine/Core/Config/Config.hpp"

#include "CelestialEngine/Core/Hub/Hub.hpp"

#include "CelestialEngine/Core/Input/Input.hpp"

#include "CelestialEngine/Core/Layers/Layers.hpp"

#include "CelestialEngine/Core/Render/Render.hpp"

#include "CelestialEngine/Core/RunLoop/RunLoop.hpp"

#include "CelestialEngine/Core/Window/Window.hpp"

#include "CelestialEngine/Core/Version.hpp"

#endif //CE_CORE_CORE_HPP
