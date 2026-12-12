//
// Module: CelestialEngine/Engine/Source/Runtime/IO/Async
// File: AsyncFileReader.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#pragma once

#ifndef CE_IO_ASYNC_ASYNCFILEREADER_HPP
#define CE_IO_ASYNC_ASYNCFILEREADER_HPP

#include "CelestialEngine/Async/Chain/Chain.hpp"
#include "CelestialEngine/Async/Coroutine/Awaiter.hpp"
#include "CelestialEngine/Async/Job/JobHandle.hpp"
#include "CelestialEngine/Async/Job/JobPriority.hpp"
#include "CelestialEngine/Async/Job/JobSystem.hpp"
#include "CelestialEngine/Async/MainThread/MainThreadQueue.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/IO/FileSystem/FileSystemError.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <cstddef>
#include <expected>
#include <functional>
#include <string>
#include <string_view>
#include <vector>


namespace CE::IO {

/// What a read hands to its completion: the whole file, or why it could not be read - ReadBytes' own answer
using ReadBytesResult = std::expected<std::vector<std::byte>, FileSystemError>;
using ReadTextResult = std::expected<std::string, FileSystemError>;

/// Called once, on the main thread, with the result of the read
using ReadBytesCompletion = std::function<void(ReadBytesResult)>;
using ReadTextCompletion = std::function<void(ReadTextResult)>;

/**
 * @class AsyncFileReader
 * @brief Reads whole files on threads of its own and hands them back on the main thread
 * @details A job system that only reads: each Read is a job whose work is FileSystem::ReadBytes. It has its own workers,
 *			not the application's: a read spends its time waiting for the disk, and waiting on the workers computation
 *			is queued for would hold that computation up for nothing.
 *
 *			Destroying the reader stops its workers after the read each one is doing, and drops every read not yet
 *			started without calling its completion
 */
class CE_IO_API AsyncFileReader {
public:
	/**
	 * @param workerCount The threads reading in parallel: at least one. A couple is enough to keep one disk busy;
	 *		  more only help with storage that serves many requests at once
	 * @param mainThreadQueue Where the completions go; must outlive the reader
	 */
	AsyncFileReader(const u32 workerCount, Async::MainThreadQueue& mainThreadQueue): _jobSystem(workerCount, mainThreadQueue) {}

public:
	/**
	 * @brief Queues a read of a whole file
	 * @param virtualPath The file, as FileSystem names it
	 * @param priority Where the read goes among the waiting ones
	 * @param completion Called once with the result, on the main thread; must not be empty
	 * @return Async::JobHandle The read's handle: keep it as long as the result is wanted, since dropping it cancels the
	 *		   read
	 */
	[[nodiscard]] Async::JobHandle ReadBytes(std::string_view virtualPath, Async::JobPriority priority, ReadBytesCompletion completion);

	/**
	 * @brief Read for a coroutine: co_await it to get the file's bytes, or why they could not be read
	 * @param virtualPath The file, as FileSystem names it; copied, so the string may go away before the read starts
	 * @param priority Where the read goes among the waiting ones
	 * @return Async::Awaiter The read, not started yet: it starts when the coroutine co_awaits it. Destroying the
	 *		   coroutine while it waits cancels the read
	 */
	[[nodiscard]] Async::Awaiter<ReadBytesResult> AsyncReadBytes(std::string_view virtualPath, Async::JobPriority priority);


	/**
	 * @brief A read as the first step of a chain: add Then steps - a decoded on the job system - and start it once
	 * @param virtualPath The file, as FileSystem names it; copied, so the string may go away before the read starts
	 * @param priority Where the read, and every later step of the chain, goes among the waiting jobs
	 * @return Async::Chain The read, not started yet: Start or co_await starts it
	 */
	[[nodiscard]] Async::Chain<ReadBytesResult> DeferReadBytes(std::string_view virtualPath, Async::JobPriority priority);

	/**
	 * @brief A read of part of a file as the first step of a chain, as DeferReadBytes: FileSystem::ReadByteRange
	 * @param virtualPath The file, as FileSystem names it; copied, so the string may go away before the read starts
	 * @param offset Where the read starts, in bytes
	 * @param maxCount The most bytes wanted; fewer come back when the file ends first
	 * @param priority Where the read, and every later step of the chain, goes among the waiting jobs
	 * @return Async::Chain The read, not started yet: Start or co_await starts it
	 */
	[[nodiscard]] Async::Chain<ReadBytesResult> DeferReadByteRange(std::string_view virtualPath, u64 offset, u64 maxCount, Async::JobPriority priority);

	/**
	 * @brief Queues a read of a whole text file
	 * @param virtualPath The file, as FileSystem names it
	 * @param priority Where the read goes among the waiting ones
	 * @param completion Called once with the result, on the main thread; must not be empty
	 * @return Async::JobHandle The read's handle: dropping it cancels the read
	 */
	[[nodiscard]] Async::JobHandle ReadText(std::string_view virtualPath, Async::JobPriority priority, ReadTextCompletion completion);


	/**
	 * @brief Text read for a coroutine: co_await it to get the file's text, or why it could not be read
	 * @param virtualPath The file, as FileSystem names it; copied, so the string may go away before the read starts
	 * @param priority Where the read goes among the waiting ones
	 * @return Async::Awaiter The read, not started yet: it starts when the coroutine co_awaits it
	 */
	[[nodiscard]] Async::Awaiter<ReadTextResult> AsyncReadText(const std::string_view virtualPath, Async::JobPriority priority);

	/**
	 * @brief A text read as the first step of a chain, as DeferReadBytes
	 * @param virtualPath The file, as FileSystem names it; copied, so the string may go away before the read starts
	 * @param priority Where the read, and every later step of the chain, goes among the waiting jobs
	 * @return Async::Chain The read, not started yet: Start or co_await starts it
	 */
	[[nodiscard]] Async::Chain<ReadTextResult> DeferReadText(const std::string_view virtualPath, const Async::JobPriority priority);

	/**
	 * @brief As JobSystem::Pause: reads only pile up, to be taken in priority order on Resume
	 */
	void Pause() { _jobSystem.Pause(); }

	/**
	 * @brief Lets the workers read again
	 */
	void Resume() { _jobSystem.Resume(); }

	/**
	 * @brief The reads not finished yet: waiting, or being read right now
	 */
	[[nodiscard]] u32 GetPendingCount() const { return _jobSystem.GetPendingCount(); }

private:
	Async::JobSystem _jobSystem;
};

}

#endif //CE_IO_ASYNC_ASYNCFILEREADER_HPP
