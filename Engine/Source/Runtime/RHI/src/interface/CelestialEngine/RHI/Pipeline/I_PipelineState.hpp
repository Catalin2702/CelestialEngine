//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Pipeline
// File: I_PipelineState.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-29
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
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
	/**
	 * @brief The descriptor the pipeline was built from
	 * @return const PipelineDescriptor& The descriptor
	 */
	[[nodiscard]] virtual const PipelineDescriptor& GetDescriptor() const = 0;
	/**
	 * @brief Which graphics API this pipeline belongs to
	 * @return Types::GraphicsApi Its backend
	 */
	[[nodiscard]] virtual Types::GraphicsApi GetGraphicApi() const = 0;
};

template <Types::GraphicsApi Api>
class I_PipelineStateBase: public I_PipelineState {
public:
	/**
	 * @brief Which graphics API this pipeline belongs to: the one the class was instantiated for
	 * @return Types::GraphicsApi Api
	 */
	[[nodiscard]] Types::GraphicsApi GetGraphicApi() const override { return Api; }
};

}

#endif //CE_RHI_PIPELINE_I_PIPELINESTATE_HPP
