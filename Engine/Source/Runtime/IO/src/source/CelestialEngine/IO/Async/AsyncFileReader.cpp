//
// Module: CelestialEngine/Engine/Source/Runtime/IO/Async
// File: AsyncFileReader.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/IO/Async/AsyncFileReader.hpp"
#include "CelestialEngine/IO/FileSystem/FileSystem.hpp"

#include <cassert>
#include <string>
#include <utility>


namespace CE::IO {

Async::JobHandle AsyncFileReader::Read(const std::string_view virtualPath, const Async::JobPriority priority, ReadCompletion completion) {
	assert(completion and "AsyncFileReader::Read: A read without a completion delivers nothing!");

	// The path is copied into the work: the caller's string_view may point at a temporary long gone when a worker
	// gets to it.
	return _jobSystem.Submit(priority,
		[path = std::string(virtualPath)] {return FileSystem::ReadBytes(path); },
		std::move(completion)
	);
}

}
