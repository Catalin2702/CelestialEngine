//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Pipeline
// File: NullPipelineCache.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-18
// Updated by: Catalin Chirosca
// Updated: 2026-12-18
//

#pragma once

#ifndef CE_RHI_PIPELINE_NULLPIPELINECACHE_HPP
#define CE_RHI_PIPELINE_NULLPIPELINECACHE_HPP

#include "CelestialEngine/RHI/Pipeline/I_PipelineCache.hpp"


namespace CE::RHI {

/**
 * @class NullPipelineCache
 * @brief The cache of a device that has none: it keeps nothing and writes nothing
 * @details An object rather than a null pointer, so GetPipelineCache can return a reference and no caller has to ask
 *			first. OpenGL uses it: macOS's driver offers no program binary format (GL_NUM_PROGRAM_BINARY_FORMATS is 0)
 */
class NullPipelineCache: public I_PipelineCache {
public:
	/**
	 * @brief Nothing to write
	 */
	void Save() override {}

public:
	/**
	 * @brief Nothing was looked up
	 * @return PipelineCacheStats Two zeros
	 */
	[[nodiscard]] PipelineCacheStats GetStats() override { return {}; }
};

}

#endif //CE_RHI_PIPELINE_NULLPIPELINECACHE_HPP
