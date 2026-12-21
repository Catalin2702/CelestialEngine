//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Pipeline/Platforms/Mac/Metal
// File: MetalPipelineCache.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-18
// Updated by: Catalin Chirosca
// Updated: 2026-12-22
//

#pragma once

#ifndef CE_RHI_PIPELINE_METALPIPELINECACHE_HPP
#define CE_RHI_PIPELINE_METALPIPELINECACHE_HPP

#include "CelestialEngine/RHI/Pipeline/I_PipelineCache.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"

#include <Foundation/Foundation.hpp>

#include <string>
#include <string_view>
#include <vector>


namespace MTL {
class BinaryArchive;
class Device;
class RenderPipelineDescriptor;
class RenderPipelineState;
}

namespace CE::RHI {

namespace Detail {

/**
 * @brief The virtual path of the manifest that names the saved archives
 * @return std::string cache://MetalPipelines.manifest
 */
[[nodiscard]] CE_RHI_API std::string GetMetalPipelineManifestPath();

/**
 * @brief The text of a manifest: the key on the first line, the archive count on the second
 * @param key The key the archives were built for; one line
 * @param archiveCount How many archives there are
 * @return std::string What MetalPipelineCache::Save writes, and ReadMetalPipelineArchiveCount reads back
 */
[[nodiscard]] CE_RHI_API std::string MakeMetalPipelineManifest(std::string_view key, u32 archiveCount);

/**
 * @brief Reads how many archives the manifest names
 * @param key Today's key
 * @return u32 The count; 0 when there is no manifest, when it is for another key or when it makes no sense
 * @details Here rather than in the .cpp so it can be tested without a GPU: a manifest written by hand into a cache://
 *			of the test's own is enough
 */
[[nodiscard]] CE_RHI_API u32 ReadMetalPipelineArchiveCount(std::string_view key);

}

/**
 * @class MetalPipelineCache
 * @brief The GPU code of the pipelines, in MTL::BinaryArchives kept in cache://
 * @details The .metallib holds AIR, which is not yet the GPU's own code: that is made when a pipeline is created, from
 *			both shaders and from the state around them (vertex layout, formats, blending). An archive keeps the result.
 *
 *			Every Save that has something to write makes one more archive, which is never touched again: Metal does not
 *			reliably write an archive twice - one that was saved or reopened, and then given another pipeline with a
 *			function it already has, fails to serialize or loses entries. A pipeline is looked up in all of them.
 *
 *			Beside the archives, a manifest: how many there are, and the key they were built for. It is written last and
 *			in one step, so it only ever names archives that are whole. Another key - other shaders, another GPU, another
 *			macOS - and the archives are left unread and overwritten. Metal would not take a wrong pipeline from them
 *			either way; the key is what stops entries nobody can use from piling up.
 *
 *			For one thread, the one that creates the pipelines
 */
class CE_RHI_API MetalPipelineCache: public I_PipelineCache {
public:
	/**
	 * @brief How many archives are kept before the cache starts again from none
	 * @details Each one is a file to open at startup and a place to look in. It takes as many runs that met new pipelines
	 *			with the same shaders to get there, and starting again costs one run its compilations
	 */
	static constexpr u32 MAX_ARCHIVES = 32;

public:
	MetalPipelineCache() = default;

	/**
	 * @brief Opens the archives of the earlier runs if they were built for the same key
	 * @param nativeDevice The device the pipelines are created on. Borrowed: the device owns this cache and outlives it
	 * @param key What the GPU code depends on besides the pipeline itself, on one line; empty turns the cache off
	 * @details Never throws: with no key or no cache:// the cache is off, and MakeRenderPipeline only compiles
	 */
	MetalPipelineCache(MTL::Device* nativeDevice, std::string key);

	MetalPipelineCache(const MetalPipelineCache&) = delete;
	MetalPipelineCache(MetalPipelineCache&&) noexcept = default;

	/**
	 * @brief Releases the archives without writing anything: see Save
	 * @details In the .cpp file because NS::SharedPtr releases a class that is only forward declared here
	 */
	~MetalPipelineCache() override;

public:
	MetalPipelineCache& operator = (const MetalPipelineCache&) = delete;
	MetalPipelineCache& operator = (MetalPipelineCache&&) noexcept = default;

public:
	/**
	 * @brief Creates a pipeline from the archives, or compiles it and keeps it for the next Save
	 * @param descriptor The complete descriptor; its binary archives are set here
	 * @param error Where Metal's reason goes when the pipeline cannot be compiled
	 * @return NS::SharedPtr<MTL::RenderPipelineState> The pipeline, or null with the reason in error
	 */
	[[nodiscard]] NS::SharedPtr<MTL::RenderPipelineState> MakeRenderPipeline(MTL::RenderPipelineDescriptor* descriptor, NS::Error** error);

	/**
	 * @brief Writes the pipelines compiled since the last time to an archive of their own, then the manifest
	 */
	void Save() override;

public:
	/**
	 * @brief How many pipelines came from the archives and how many were compiled
	 * @return PipelineCacheStats The counts since the cache was opened
	 */
	[[nodiscard]] PipelineCacheStats GetStats() override { return _stats; }

private:
	/**
	 * @brief Opens the archives the manifest names, all of them or none
	 */
	void _OpenSavedArchives();

	/**
	 * @brief Looks a pipeline up in every archive, compiling nothing
	 * @param descriptor The complete descriptor
	 * @return NS::SharedPtr<MTL::RenderPipelineState> The pipeline, or null when no archive has it
	 */
	[[nodiscard]] NS::SharedPtr<MTL::RenderPipelineState> _FindRenderPipeline(MTL::RenderPipelineDescriptor* descriptor) const;

	/**
	 * @brief Adds a pipeline that was just compiled to the archive the next Save writes, opening one if there is none
	 * @param descriptor The complete descriptor
	 */
	void _KeepRenderPipeline(MTL::RenderPipelineDescriptor* descriptor);

private:
	MTL::Device* _nativeDevice = nullptr; ///< Borrowed: see the constructor

	/// The archives already on disk, only read from here on
	std::vector<NS::SharedPtr<MTL::BinaryArchive>> _nativeSavedArchives;
	/// What was compiled since the last Save. Null when nothing was
	NS::SharedPtr<MTL::BinaryArchive> _nativeOpenArchive;

	std::string _key; ///< Empty when the cache is off
	u32 _savedArchiveCount = 0; ///< How many the manifest names, and so the number of the next one

	PipelineCacheStats _stats;
};

}

#endif //CE_RHI_PIPELINE_METALPIPELINECACHE_HPP
