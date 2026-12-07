//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Device
// File: Device.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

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
