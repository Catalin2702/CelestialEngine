//
// Module: CelestialEngine/Engine/Source/Runtime/Native/Platforms/Apple
// File: Apple.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

/**
 * @file Apple.hpp
 * @brief Umbrella header for the Apple module
 * @details One include for the Apple platform layer: the metal-cpp wrappers. Only meaningful on macOS, where the module
 *			is built at all. The ImGui bridge moved to Core (CelestialEngine/Core/Layers/ImGui/Platforms/Mac/Metal/ImGuiMetalBridge.h).
 */

#pragma once

#ifndef CE_NATIVE_APPLE_APPLE_HPP
#define CE_NATIVE_APPLE_APPLE_HPP

#include "CelestialEngine/Native/Platforms/Apple/MetalCpp/MetalCpp.hpp"

#endif //CE_NATIVE_APPLE_APPLE_HPP
