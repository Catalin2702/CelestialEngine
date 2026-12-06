//
// Module: CelestialEngine/Engine/Source/Runtime/Async/MainThread
// File: MainThreadQueue.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_ASYNC_MAINTHREAD_MAINTHREADQUEUE_HPP
#define CE_ASYNC_MAINTHREAD_MAINTHREADQUEUE_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <functional>
#include <mutex>
#include <stop_token>
#include <vector>


namespace CE::Async {

/**
 * @class MainThreadQueue
 * @brief Functions posted from any thread, run on the thread that drains the queue - the main one
 * @details The way back from a worker: what a job's result is for - creating a texture, touching a layer - belongs to the
 *			main thread, where the graphics context is current and nothing needs a lock. A worker posts it here, and the
 *			application drains the queue twice a frame: at the start of Tick, and again after the present.
 *
 *			Destroying the queue drops whatever is still in it without calling it
 */
class CE_ASYNC_API MainThreadQueue {
public:
	/// A function to run on the main thread. Copyable (std::function): what it captures must be too
	using Task = std::function<void()>;

public:
	MainThreadQueue() = default;

	MainThreadQueue(const MainThreadQueue&) = delete;
	MainThreadQueue(MainThreadQueue&&) noexcept = delete;

	~MainThreadQueue() = default;

public:
	MainThreadQueue& operator = (const MainThreadQueue&) = delete;
	MainThreadQueue& operator = (MainThreadQueue&&) noexcept = delete;

public:
	/**
	 * @brief Queues a function for the next Drain; callable from any thread
	 * @param task What to run; must not be empty
	 * @param stopToken Checked by Drain right before running the task, which is skipped if a stop was requested. The
	 *		  default token can never be stopped: the task always runs
	 */
	void Post(Task task, std::stop_token stopToken = {});

	/**
	 * @brief Runs, on the calling thread, every task posted before the call
	 * @return u32 The tasks run; a stopped one is skipped and not counted
	 * @details Takes the tasks under the lock and runs them without it: a task may post another one without
	 *			deadlocking. What a task posts runs at the next Drain, so a task that keeps posting itself cannot hold the
	 *			frame forever
	 */
	u32 Drain();

	/**
	 * @brief The tasks waiting for the next Drain, stopped ones included
	 */
	[[nodiscard]] u32 GetCount() const;

private:
	struct Entry {
		std::stop_token stopToken;
		Task task;
	};

private:
	mutable std::mutex _mutex; ///< Guards _entries
	std::vector<Entry> _entries;
};

}

#endif //CE_ASYNC_MAINTHREAD_MAINTHREADQUEUE_HPP
