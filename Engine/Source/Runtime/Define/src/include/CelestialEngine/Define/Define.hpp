//
// Module: CelestialEngine/Engine/Source/Runtime/Define
// File: Define.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-05
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

/**
 * @file Define.hpp
 * @brief Umbrella header for the Define module
 * @details One include for the macros every module may use: export macros, platform and build configuration,
 *			binding and logging. A macro that names a type of a higher module lives in that module instead
 *			(EVENT_CLASS_TYPE in CelestialEngine/Events/EventMacros.hpp), since Define links nothing but CE_Config. BIT is in
 *			CelestialEngine/Types/Var/Vars.hpp, next to the integer aliases.
 */

#pragma once

#ifndef CE_DEFINE_DEFINE_HPP
#define CE_DEFINE_DEFINE_HPP

#include "CelestialEngine/Define/Bind.hpp"
#include "CelestialEngine/Define/Config.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Define/Log.hpp"

#endif //CE_DEFINE_DEFINE_HPP
