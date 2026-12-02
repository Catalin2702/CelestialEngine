//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Pipeline
// File: I_PipelineState.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-29
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#pragma once

#ifndef CE_RHI_PIPELINE_I_PIPELINESTATE_HPP
#define CE_RHI_PIPELINE_I_PIPELINESTATE_HPP

#include "CelestialEngine/Types/Types.hpp"


namespace CE::RHI {

struct PipelineDescriptor;

class I_PipelineState {
public:
	virtual ~I_PipelineState() = default;

public:
	[[nodiscard]] virtual const PipelineDescriptor& GetDescriptor() const = 0;
	[[nodiscard]] virtual Types::GraphicsApi GetGraphicApi() const = 0;
};

template <Types::GraphicsApi Api>
class I_PipelineStateBase: public I_PipelineState {
public:
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return Api; }
};

}

#endif //CE_RHI_PIPELINE_I_PIPELINESTATE_HPP
