//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Pipeline
// File: Pipeline.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-19
//

#pragma once

#ifndef CE_RHI_PIPELINE_PIPELINE_HPP
#define CE_RHI_PIPELINE_PIPELINE_HPP

#include "CelestialEngine/Define/Config.hpp"

#include "CelestialEngine/RHI/Pipeline/I_PipelineCache.hpp"
#include "CelestialEngine/RHI/Pipeline/I_PipelineState.hpp"

#include "CelestialEngine/RHI/Pipeline/NullPipelineCache.hpp"
#include "CelestialEngine/RHI/Pipeline/PipelineDescriptor.hpp"

#if CE_RENDER_OPENGL
#include "CelestialEngine/RHI/Pipeline/Platforms/Common/OpenGl/OpenGlPipelineState.hpp"
#endif

#if CE_RENDER_METAL
#include "CelestialEngine/RHI/Pipeline/Platforms/Mac/Metal/MetalPipelineCache.hpp"
#include "CelestialEngine/RHI/Pipeline/Platforms/Mac/Metal/MetalPipelineState.hpp"
#endif

#endif //CE_RHI_PIPELINE_PIPELINE_HPP
