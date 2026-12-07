//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Shader
// File: Shader.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

#pragma once

#ifndef CE_RHI_SHADER_SHADER_HPP
#define CE_RHI_SHADER_SHADER_HPP

#include "CelestialEngine/Define/Config.hpp"

#include "CelestialEngine/RHI/Shader/I_ShaderModule.hpp"
#include "CelestialEngine/RHI/Shader/ShaderModuleDescriptor.hpp"

#if CE_RENDER_OPENGL
#include "CelestialEngine/RHI/Shader/Platforms/Common/OpenGl/OpenGlShaderCompiler.hpp"
#include "CelestialEngine/RHI/Shader/Platforms/Common/OpenGl/OpenGlShaderModule.hpp"
#endif

#if CE_RENDER_METAL
#include "CelestialEngine/RHI/Shader/Platforms/Mac/Metal/MetalShaderLibrary.hpp"
#include "CelestialEngine/RHI/Shader/Platforms/Mac/Metal/MetalShaderModule.hpp"
#endif

#endif //CE_RHI_SHADER_SHADER_HPP
