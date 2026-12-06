//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Job
// File: JobSystem.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#include "CelestialEngine/Async/Job/JobSystem.hpp"

#include <algorithm>
#include <cassert>

namespace CE::Async {

#pragma region Queue

bool JobSystem::ServedAfter::operator () (const Request& a, const Request& b) const {
	if (a.priority != b.priority)
		return a.priority < b.priority;

	// Same priority: the later arrival is served after - first come, first served
	return a.sequence > b.sequence;
}

void JobSystem::Pause() {
	const std::scoped_lock lock{_mutex};
	_paused = true;
}

void JobSystem::Resume() {
	{
		const std::scoped_lock lock{_mutex};
		_paused = false;
	}

	// Every worker: the whole batch queued while paused is waiting.
	_wakeUp.notify_all();
}

u32 JobSystem::GetPendingCount() const {
	const std::scoped_lock lock{_mutex};
	return static_cast<u32>(_queue.size()) + _running;
}

JobHandle JobSystem::_Enqueue(const JobPriority priority, Job job) {
	// The source stays with the handle, the token goes with the job: two views of the shared stop state
	std::stop_source source;

	{
		const std::scoped_lock lock{_mutex};
		_queue.push_back({
			.priority = priority,
			.sequence = _nextSequence++,
			.stopToken = source.get_token(),
			.job = std::move(job),
		});
		std::ranges::push_heap(_queue, ServedAfter{});
	}

	// After the lock is released, so the worker that wakes does not block straight away on the mutex we still hold.
	_wakeUp.notify_one();

	return JobHandle{std::move(source)};
}
void JobSystem::_Enqueue(const JobPriority priority, std::stop_token stopToken, Job job) {
	{
		const std::scoped_lock lock{_mutex};
		_queue.push_back({
			.priority = priority,
			.sequence = _nextSequence++,
			.stopToken = std::move(stopToken),
			.job = std::move(job)
		});
		std::ranges::push_heap(_queue, ServedAfter{});
	}

	// After the lock is released, so the worker that wakes does not block straight away on the mutex we still hold.
	_wakeUp.notify_one();
}

void Detail::EnqueueStep(JobSystem& jobSystem, JobPriority priority, std::stop_token stopToken, std::function<void()> step) {
	// Cancelled while the step before was running: queueing this one would only have a worker skip it.
	if (stopToken.stop_requested())
		return;

	jobSystem._Enqueue(priority, std::move(stopToken), [step = std::move(step)](const std::stop_token&) { step(); });
}

#pragma endregion

#pragma region Workers

JobSystem::JobSystem(const u32 workerCount, MainThreadQueue& mainThreadQueue): _mainThreadQueue(mainThreadQueue) {
	assert(workerCount > 0 and "JobSystem::JobSystem: At least one worker is needed, or no job ever runs!");

	_workers.reserve(workerCount);
	for (u32 index = 0; index < workerCount; ++index) {
		// jthread hands the loop a stop_token of its own; the destructor uses it to end the loop.
		_workers.emplace_back([this](const std::stop_token& stopToken) { _WorkerLoop(stopToken); });
	}
}

JobSystem::~JobSystem() {
	// Every worker is told to stop first, so they wind down together; each jthread's destructor then joins its thread.
	// A worker in the middle of a job finishes that job before it sees the request.
	for (auto& worker: _workers)
		worker.request_stop();
}

void JobSystem::_WorkerLoop(const std::stop_token& stopToken) {
	while (true) {
		Request request;

		{
			std::unique_lock lock{_mutex};

			// Sleeps until there is something to take, or until the system stops: the stop_token overload of wait
			// wakes on request_stop by itself, so the destructor needs no notify of its own.
			_wakeUp.wait(lock, stopToken, [this] { return not _paused and not _queue.empty(); });
			if (stopToken.stop_requested())
				return;

			// pop_heap moves the most urgent job to the back, where it can be moved out: the front of a heap (like
			// std::priority_queue::top) is only reachable as const, and a std::function would be copied.
			std::ranges::pop_heap(_queue, ServedAfter{});
			request = std::move(_queue.back());
			_queue.pop_back();
			++_running;
		}

		// Outside the lock: the work is the slow part, and the other workers and Submit must not wait for it.
		// Cancelled while it waited: the work is not even started.
		if (not request.stopToken.stop_requested())
			request.job(request.stopToken);

		const std::scoped_lock lock{_mutex};
		--_running;
	}
}

#pragma endregion

}
