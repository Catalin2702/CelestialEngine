//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Pipeline/Platforms/Mac/Metal
// File: MetalPipelineCache.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-18
// Updated by: Catalin Chirosca
// Updated: 2026-12-19
//

#include "CelestialEngine/RHI/Pipeline/Platforms/Mac/Metal/MetalPipelineCache.hpp"
#include "CelestialEngine/IO/FileSystem/FileSystem.hpp"
#include "CelestialEngine/Native/Platforms/Apple/MetalCpp/Foundation/NsAutoreleasePool.hpp"
#include "CelestialEngine/Tools/Log/Log.hpp"

#include <Metal/Metal.hpp>

#include <cassert>
#include <charconv>
#include <format>
#include <string_view>
#include <utility>


namespace CE::RHI {

namespace {

/**
 * @brief The virtual path of a saved archive
 * @param index Its number, from 0
 * @return std::string The path
 */
std::string GetArchivePath(const u32 index) {
	return IO::VirtualPath::Compose(IO::Mount::Cache, std::format("MetalPipelines.{}.archive", index));
}

/**
 * @brief The text of a Metal error, which may be missing
 * @param error The error, or null
 * @return const char* Its description
 */
const char* Describe(const NS::Error* error) {
	return error ? error->localizedDescription()->utf8String() : "no reason given";
}

/**
 * @brief A virtual path as the file URL Metal asks for
 * @param virtualPath The path
 * @return NS::URL* The URL, autoreleased; null when the path does not resolve
 */
NS::URL* MakeFileUrl(const std::string_view virtualPath) {
	const auto path = IO::FileSystem::ToNativePath(virtualPath);
	if (not path) [[unlikely]]
		return nullptr;

	return NS::URL::fileURLWithPath(NS::String::string(path->c_str(), NS::UTF8StringEncoding));
}

/**
 * @brief Opens the archive of a file, or makes an empty one
 * @param nativeDevice The device
 * @param url The file; null for an empty archive
 * @return NS::SharedPtr<MTL::BinaryArchive> The archive; null - logged - when Metal refuses it
 */
NS::SharedPtr<MTL::BinaryArchive> OpenArchive(MTL::Device* nativeDevice, const NS::URL* url) {
	const auto descriptor = NS::TransferPtr(MTL::BinaryArchiveDescriptor::alloc()->init());
	descriptor->setUrl(url);

	NS::Error* error = nullptr;
	auto archive = NS::TransferPtr(nativeDevice->newBinaryArchive(descriptor.get(), &error));

	if (not archive) [[unlikely]] {
		CE_CORE_WARN("MetalPipelineCache: Metal refused {} archive ({})", url ? "a saved" : "an empty", Describe(error));
	}

	return archive;
}

}

namespace Detail {

std::string GetMetalPipelineManifestPath() {
	return IO::VirtualPath::Compose(IO::Mount::Cache, "MetalPipelines.manifest");
}

std::string MakeMetalPipelineManifest(const std::string_view key, const u32 archiveCount) {
	return std::format("{}\n{}\n", key, archiveCount);
}

u32 ReadMetalPipelineArchiveCount(const std::string_view key) {
	// No manifest is the first run, or a cache the system has emptied: not worth a line in the log
	const auto manifest = IO::FileSystem::ReadText(GetMetalPipelineManifestPath());
	if (not manifest)
		return 0;

	const std::string_view text{*manifest};
	const auto keyEnd = text.find('\n');
	if (keyEnd == std::string_view::npos or text.substr(0, keyEnd) != key)
		return 0;

	// from_chars leaves the count alone when there is no number to read, or one too large for a u32
	const auto number = text.substr(keyEnd + 1);
	u32 count = 0;
	std::from_chars(number.data(), number.data() + number.size(), count);
	return count;
}

}

MetalPipelineCache::MetalPipelineCache(MTL::Device* nativeDevice, std::string key): _nativeDevice(nativeDevice) {
	assert(_nativeDevice and "MetalPipelineCache::MetalPipelineCache: A pipeline cache needs a device!");

	if (key.empty())
		return;

	if (not IO::FileSystem::IsMounted(IO::CACHE_MOUNT)) {
		CE_CORE_WARN("MetalPipelineCache::MetalPipelineCache: No '{}://', so every pipeline is compiled at every run", IO::CACHE_MOUNT);
		return;
	}

	_key = std::move(key);
	_OpenSavedArchives();
}

MetalPipelineCache::~MetalPipelineCache() = default;

NS::SharedPtr<MTL::RenderPipelineState> MetalPipelineCache::MakeRenderPipeline(MTL::RenderPipelineDescriptor* descriptor, NS::Error** error) {
	assert(_nativeDevice and "MetalPipelineCache::MakeRenderPipeline: The cache was never given a device!");

	if (const auto found = _FindRenderPipeline(descriptor)) {
		++_stats.hitCount;
		return found;
	}

	auto compiled = NS::TransferPtr(_nativeDevice->newRenderPipelineState(descriptor, error));
	if (not compiled) [[unlikely]]
		return compiled;

	++_stats.missCount;
	_KeepRenderPipeline(descriptor);

	return compiled;
}

void MetalPipelineCache::Save() {
	if (not _nativeOpenArchive) {
		CE_CORE_TRACE("MetalPipelineCache::Save: Nothing new to write ({} from the cache, {} compiled)", _stats.hitCount, _stats.missCount);
		return;
	}

	const Native::NsAutoreleasePool autoreleasePool;

	// Taken out of the open slot whatever happens next: an archive is written once, so even one that fails is not tried
	// again - its pipelines are compiled by the next run, as if they had never been kept
	const auto archive = std::exchange(_nativeOpenArchive, {});

	// Straight to its final name: until the manifest counts it, half a file there is a file nobody reads
	const auto archivePath = GetArchivePath(_savedArchiveCount);
	NS::Error* error = nullptr;
	if (const auto url = MakeFileUrl(archivePath); not url or not archive->serializeToURL(url, &error)) [[unlikely]] {
		CE_CORE_WARN("MetalPipelineCache::Save: '{}' was not written ({})", archivePath, Describe(error));
		return;
	}

	// The step that makes the archive count. WriteText replaces the file in one go: the old manifest or the new one
	const auto manifestPath = Detail::GetMetalPipelineManifestPath();
	if (const auto written = IO::FileSystem::WriteText(manifestPath, Detail::MakeMetalPipelineManifest(_key, _savedArchiveCount + 1)); not written) [[unlikely]] {
		CE_CORE_WARN("MetalPipelineCache::Save: '{}' was not written ({})", manifestPath, written.error());
		return;
	}

	_nativeSavedArchives.push_back(archive);
	++_savedArchiveCount;

	CE_CORE_INFO("MetalPipelineCache::Save: '{}' written ({} from the cache, {} compiled)", archivePath, _stats.hitCount, _stats.missCount);
}

void MetalPipelineCache::_OpenSavedArchives() {
	const auto archiveCount = Detail::ReadMetalPipelineArchiveCount(_key);
	if (archiveCount > MAX_ARCHIVES)
		return;

	const Native::NsAutoreleasePool autoreleasePool;

	_nativeSavedArchives.reserve(archiveCount);
	for (u32 i = 0; i < archiveCount; ++i) {
		auto archive = OpenArchive(_nativeDevice, MakeFileUrl(GetArchivePath(i)));

		// One damaged or missing file and the whole cache starts again, from archive 0: everything in it can be compiled
		// again, and a cache with a hole would warn about it at every run
		if (not archive) [[unlikely]] {
			_nativeSavedArchives.clear();
			return;
		}

		_nativeSavedArchives.push_back(std::move(archive));
	}

	_savedArchiveCount = archiveCount;
}

NS::SharedPtr<MTL::RenderPipelineState> MetalPipelineCache::_FindRenderPipeline(MTL::RenderPipelineDescriptor* descriptor) const {
	std::vector<const NS::Object*> archives;
	archives.reserve(_nativeSavedArchives.size() + 1);
	for (const auto& archive: _nativeSavedArchives)
		archives.push_back(archive.get());

	// The open one too: the same pipeline asked for twice in a run is compiled once
	if (_nativeOpenArchive)
		archives.push_back(_nativeOpenArchive.get());

	if (archives.empty())
		return {};

	const auto archiveList = NS::TransferPtr(NS::Array::alloc()->init(archives.data(), archives.size()));
	descriptor->setBinaryArchives(archiveList.get());

	// Told to fail rather than compile what the archives lack: without the option Metal compiles it without a word, and
	// nothing would say which pipelines are still to be kept. A miss is the expected answer, so its error is not read
	return NS::TransferPtr(_nativeDevice->newRenderPipelineState(descriptor, MTL::PipelineOptionFailOnBinaryArchiveMiss, nullptr, nullptr));
}

void MetalPipelineCache::_KeepRenderPipeline(MTL::RenderPipelineDescriptor* descriptor) {
	if (_key.empty())
		return;

	if (not _nativeOpenArchive)
		_nativeOpenArchive = OpenArchive(_nativeDevice, nullptr);
	if (not _nativeOpenArchive) [[unlikely]]
		return;

	// Not the caller's error: the pipeline itself is fine, only the next run will have to compile it again
	NS::Error* error = nullptr;
	if (not _nativeOpenArchive->addRenderPipelineFunctions(descriptor, &error)) [[unlikely]] {
		CE_CORE_WARN("MetalPipelineCache::_KeepRenderPipeline: A pipeline could not be added to the archive ({})", Describe(error));
	}
}

}
