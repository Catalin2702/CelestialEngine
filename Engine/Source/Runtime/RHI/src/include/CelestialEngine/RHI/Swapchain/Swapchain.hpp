//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Swapchain
// File: Swapchain.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

#pragma once

#ifndef CE_RHI_SWAPCHAIN_SWAPCHAIN_HPP
#define CE_RHI_SWAPCHAIN_SWAPCHAIN_HPP

#include "CelestialEngine/Define/Config.hpp"

#include "CelestialEngine/RHI/Swapchain/I_Swapchain.hpp"

#if CE_RENDER_OPENGL
#include "CelestialEngine/RHI/Swapchain/Platforms/Common/OpenGl/OpenGlSwapchain.hpp"
#endif

#if CE_RENDER_METAL
#include "CelestialEngine/RHI/Swapchain/Platforms/Mac/Metal/MetalSwapchain.hpp"
#endif

#endif //CE_RHI_SWAPCHAIN_SWAPCHAIN_HPP
