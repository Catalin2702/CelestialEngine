//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Buffer
// File: Buffer.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

#pragma once

#ifndef CE_RHI_BUFFER_BUFFER_HPP
#define CE_RHI_BUFFER_BUFFER_HPP

#include "CelestialEngine/Define/Config.hpp"

#include "CelestialEngine/RHI/Buffer/I_Buffer.hpp"
#include "CelestialEngine/RHI/Buffer/I_VertexArray.hpp"

#if CE_RENDER_OPENGL
#include "CelestialEngine/RHI/Buffer/Platforms/Common/OpenGl/OpenGlBuffer.hpp"
#include "CelestialEngine/RHI/Buffer/Platforms/Common/OpenGl/OpenGlVertexArray.hpp"
#endif

#if CE_RENDER_METAL
#include "CelestialEngine/RHI/Buffer/Platforms/Mac/Metal/MetalBuffer.hpp"
#endif

#endif //CE_RHI_BUFFER_BUFFER_HPP
