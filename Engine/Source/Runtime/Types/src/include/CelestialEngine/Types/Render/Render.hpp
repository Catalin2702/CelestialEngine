//
// Module: CelestialEngine/Engine/Source/Runtime/Types/Render
// File: Render.hpp
// Created by: Catalin Chirosca
// Created: 2026-03-19
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

/**
 * @file Render.hpp
 * @brief Umbrella header for the Render sub-module of Types
 * @details Pulls in every rendering type the module defines, so a translation unit that needs several of them
 *			names one header instead of eight. Backend conversions are not here: they live with the backend
 *			that uses them (RHI/Conversion).
 */

#pragma once

#ifndef CE_TYPES_RENDER_RENDER_HPP
#define CE_TYPES_RENDER_RENDER_HPP

#include "CelestialEngine/Types/Render/AttachmentAction.hpp"
#include "CelestialEngine/Types/Render/BlendFactor.hpp"
#include "CelestialEngine/Types/Render/Camera.hpp"
#include "CelestialEngine/Types/Render/Color.hpp"
#include "CelestialEngine/Types/Render/Compare.hpp"
#include "CelestialEngine/Types/Render/CullMode.hpp"
#include "CelestialEngine/Types/Render/GraphicsApi.hpp"
#include "CelestialEngine/Types/Render/PixelFormat.hpp"
#include "CelestialEngine/Types/Render/PrimitiveTopology.hpp"
#include "CelestialEngine/Types/Render/Sampler.hpp"
#include "CelestialEngine/Types/Render/Shader.hpp"
#include "CelestialEngine/Types/Render/ShaderConstants.hpp"
#include "CelestialEngine/Types/Render/ShaderDataType.hpp"
#include "CelestialEngine/Types/Render/TextureUsage.hpp"


#endif //CE_TYPES_RENDER_RENDER_HPP
