//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Command
// File: Command.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

/**
 * @file Command.hpp
 * @brief Umbrella header for the Command part of the Core renderer
 * @details One include for everything a frame is recorded with: render pass, viewport, the encoder interface and
 *			its per- backend encoders. Backend-specific headers come along too, each only where its backend is
 *			compiled in - CE_RENDER_* for the graphics ones, CE_WINDOW_* for the window ones, both chosen by
 *			CE_RENDER_BACKENDS - the same split CelestialEngine/Types/Render/Render.hpp makes.
 */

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
