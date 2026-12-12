//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Pipeline
// File: PipelineDescriptor.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-29
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#pragma once

#ifndef CE_RHI_PIPELINE_PIPELINEDESCRIPTOR_HPP
#define CE_RHI_PIPELINE_PIPELINEDESCRIPTOR_HPP

#include "CelestialEngine/RHI/Buffer/I_Buffer.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include <array>
#include <memory>


namespace CE::RHI {

class I_ShaderModule;

struct CE_RHI_API DepthState {
	bool testEnabled = true;
	bool writeEnabled = true;
	Types::CompareFunc compareFunc = Types::CompareFunc::Less;
};

struct CE_RHI_API BlendState {
	bool enabled = true;

	Types::BlendFactor sourceColor = Types::BlendFactor::SrcAlpha;
	Types::BlendFactor destinationColor = Types::BlendFactor::OneMinusSrcAlpha;

	/// The alpha channel is blended separately: reusing the colour factors would multiply the incoming alpha by
	/// itself, which is why straight alpha blending wants One / OneMinusSrcAlpha here
	Types::BlendFactor sourceAlpha = Types::BlendFactor::One;
	Types::BlendFactor destinationAlpha = Types::BlendFactor::OneMinusSrcAlpha;

	/**
	 * @brief Checks the two destination slots against the one factor no API accepts on that side
	 */
	[[nodiscard]] bool HasValidDestinationFactors() const {
		return Types::IsValidDestinationFactor(destinationColor) and Types::IsValidDestinationFactor(destinationAlpha);
	}
};

struct CE_RHI_API RenderTargetFormats {
	std::array<Types::PixelFormat, Types::MAX_COLOR_ATTACHMENTS> colors = {Types::PixelFormat::BGRA8Unorm};
	u32 colorCount = 1;
	Types::PixelFormat depth = Types::PixelFormat::Depth32Float;
};

struct CE_RHI_API PipelineDescriptor {
	/// Shared, not owned: one module compiled once can back several pipelines, and the pipeline must keep it alive
	/// for as long as it might be relinked
	std::shared_ptr<I_ShaderModule> vertexShader;
	std::shared_ptr<I_ShaderModule> fragmentShader;

	/// Describes how the vertex buffers feed the vertex stage. Backends that compile the layout into the pipeline turn
	/// this into their own vertex descriptor; those that cannot separate format from buffers use it only to validate
	/// what the encoder is handed
	BufferLayout vertexLayout;

	Types::PrimitiveTopology topology = Types::PrimitiveTopology::TriangleList;
	Types::CullMode cullMode = Types::CullMode::Back;
	Types::FrontFace frontFace = Types::FrontFace::CounterClockwise;
	DepthState depthState;
	BlendState blendState;
	RenderTargetFormats formats;

	/**
	 * @brief Whether both stages are there: a module is null when its shader could not be loaded
	 * @return bool True when neither module is null
	 */
	[[nodiscard]] bool HasShaders() const { return vertexShader and fragmentShader; }
};

}

#endif //CE_RHI_PIPELINE_PIPELINEDESCRIPTOR_HPP
