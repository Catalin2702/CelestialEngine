//
// Module: CelestialEngine/Engine/Source/Runtime/IO/Async
// File: AsyncFileReader.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#include "CelestialEngine/IO/Async/AsyncFileReader.hpp"
#include "CelestialEngine/IO/FileSystem/FileSystem.hpp"

#include <cassert>
#include <string>
#include <utility>


namespace CE::IO {

Async::JobHandle AsyncFileReader::ReadBytes(const std::string_view virtualPath, const Async::JobPriority priority, ReadBytesCompletion completion) {
	assert(completion and "AsyncFileReader::ReadBytes: A read without a completion delivers nothing!");

	// The path is copied into the work: the caller's string_view may point at a temporary long gone when a worker
	// gets to it.
	return _jobSystem.Submit(priority,
		[path = std::string(virtualPath)] {return FileSystem::ReadBytes(path); },
		std::move(completion)
	);
}

Async::JobHandle AsyncFileReader::ReadText(std::string_view virtualPath, Async::JobPriority priority, ReadTextCompletion completion) {
	assert(completion and "AsyncFileReader::ReadText: A read without a completion delivers nothing!");

	// The path is copied into the work: the caller's string_view may point at a temporary long gone when a worker
	// gets to it.
	return _jobSystem.Submit(priority,
		[path = std::string(virtualPath)]{return FileSystem::ReadText(path); },
		std::move(completion)
	);
}
Async::Chain<ReadBytesResult> AsyncFileReader::DeferReadBytes(const std::string_view virtualPath, const Async::JobPriority priority) {
	// Copied for the same reason as in ReadBytes, and earlier still: a chain may be started long after it is built.
	return _jobSystem.Defer(priority, [path = std::string(virtualPath)] { return FileSystem::ReadBytes(path); });
}
Async::Chain<ReadTextResult> AsyncFileReader::DeferReadText(const std::string_view virtualPath, const Async::JobPriority priority) {
	return _jobSystem.Defer(priority, [path = std::string(virtualPath)] { return FileSystem::ReadText(path); });
}

}
