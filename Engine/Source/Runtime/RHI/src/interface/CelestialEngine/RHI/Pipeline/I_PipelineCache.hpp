//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Pipeline
// File: I_PipelineCache.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-18
// Updated by: Catalin Chirosca
// Updated: 2026-12-18
//

#pragma once

#ifndef CE_RHI_PIPELINE_I_PIPELINECACHE_HPP
#define CE_RHI_PIPELINE_I_PIPELINECACHE_HPP

#include "CelestialEngine/Types/Var/Vars.hpp"


namespace CE::RHI {

/**
 * @struct PipelineCacheStats
 * @brief Where the pipelines built so far came from
 */
struct PipelineCacheStats {
	u32 hitCount = 0; ///< Found in the cache: no shader was compiled for them
	u32 missCount = 0; ///< Compiled by the driver, and added to the cache
};

/**
 * @class I_PipelineCache
 * @brief The machine code the driver made of the pipelines, kept from one run to the next
 * @details One per device, opened with it. CreatePipelineState looks every pipeline up and adds the ones it had to
 *			compile: a caller never asks for anything, it only says when the cache is worth writing down. Where it is
 *			kept (cache://) and when it stops being valid are the backend's to know.
 *
 *			A cache is never needed: without one, or with one that cannot be read, every pipeline is compiled and nothing
 *			else changes. So nothing here fails - what goes wrong is logged
 */
class I_PipelineCache {
public:
	virtual ~I_PipelineCache() = default;

public:
	/**
	 * @brief Writes the cache to disk, if a pipeline was added to it since the last time
	 * @details Takes tens of milliseconds when there is something to write, so never inside a frame: after the pipelines
	 *			of a loading, and when the application ends
	 */
	virtual void Save() = 0;

public:
	/**
	 * @brief Where the pipelines built so far came from
	 * @return PipelineCacheStats The counts since the device was created
	 */
	[[nodiscard]] virtual PipelineCacheStats GetStats() = 0;
};

}

#endif //CE_RHI_PIPELINE_I_PIPELINECACHE_HPP
