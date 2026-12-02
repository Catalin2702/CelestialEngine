//
// Module: CelestialEngine/Engine/Source/Runtime/RHI
// File: RHI.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-24
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

/**
 * @file RHI.hpp
 * @brief Umbrella header for the RHI module
 * @details One include for the whole Render Hardware Interface, through the umbrella of each of its parts. The
 *			backend conversion tables (RHI/Conversion) are left out: only the backends themselves use them.
 */

#pragma once

#ifndef CE_RHI_RHI_HPP
#define CE_RHI_RHI_HPP

#include "CelestialEngine/RHI/Buffer/Buffer.hpp"

#include "CelestialEngine/RHI/Command/Command.hpp"

#include "CelestialEngine/RHI/Device/Device.hpp"

#include "CelestialEngine/RHI/Pipeline/Pipeline.hpp"

#include "CelestialEngine/RHI/Shader/Shader.hpp"

#include "CelestialEngine/RHI/Surface/Surface.hpp"

#include "CelestialEngine/RHI/Swapchain/Swapchain.hpp"

#include "CelestialEngine/RHI/Texture/Texture.hpp"

#endif //CE_RHI_RHI_HPP
