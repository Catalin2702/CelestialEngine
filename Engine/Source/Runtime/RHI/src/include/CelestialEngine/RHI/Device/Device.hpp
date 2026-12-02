//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Device
// File: Device.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

/**
 * @file Device.hpp
 * @brief Umbrella header for the Device part of the Core renderer
 * @details One include for everything the graphics device is made of: its interface and the per-backend devices.
 *			Backend- specific headers come along too, each only where its backend is compiled in - CE_RENDER_* for
 *			the graphics ones, CE_WINDOW_* for the window ones, both chosen by CE_RENDER_BACKENDS - the same split
 *			CelestialEngine/Types/Render/Render.hpp makes.
 */

#pragma once

#ifndef CE_RHI_DEVICE_DEVICE_HPP
#define CE_RHI_DEVICE_DEVICE_HPP

#include "CelestialEngine/Define/Config.hpp"

#include "CelestialEngine/RHI/Device/I_GraphicDevice.hpp"

#if CE_RENDER_OPENGL
#include "CelestialEngine/RHI/Device/Platforms/Common/OpenGl/OpenGlGraphicDevice.hpp"
#endif

#if CE_RENDER_METAL
#include "CelestialEngine/RHI/Device/Platforms/Mac/Metal/MetalGraphicDevice.hpp"
#endif

#endif //CE_RHI_DEVICE_DEVICE_HPP
