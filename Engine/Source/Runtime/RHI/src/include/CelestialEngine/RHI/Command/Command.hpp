//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Command
// File: Command.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

#pragma once

#ifndef CE_RHI_COMMAND_COMMAND_HPP
#define CE_RHI_COMMAND_COMMAND_HPP

#include "CelestialEngine/Define/Config.hpp"

#include "CelestialEngine/RHI/Command/I_CommandEncoder.hpp"
#include "CelestialEngine/RHI/Command/RenderPassDescriptor.hpp"
#include "CelestialEngine/RHI/Command/Viewport.hpp"

#if CE_RENDER_OPENGL
#include "CelestialEngine/RHI/Command/Platforms/Common/OpenGl/OpenGlCommandEncoder.hpp"
#endif

#if CE_RENDER_METAL
#include "CelestialEngine/RHI/Command/Platforms/Mac/Metal/MetalCommandEncoder.hpp"
#endif

#endif //CE_RHI_COMMAND_COMMAND_HPP
