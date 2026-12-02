//
// Module: CelestialEngine/Engine/Source/Runtime/Async/MainThread
// File: MainThreadQueue.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/Async/MainThread/MainThreadQueue.hpp"

#include <cassert>


namespace CE::Async {

void MainThreadQueue::Post(Task task, std::stop_token stopToken) {
	assert(task and "MainThreadQueue::Post: An empty task would throw when Drain calls it!");

	const std::scoped_lock lock{_mutex};
	_entries.push_back({
		.stopToken = std::move(stopToken),
		.task = std::move(task)
	});
}

u32 MainThreadQueue::Drain() {
	// Taken in one go and run without the lock: a task that posts another one would otherwise deadlock on the mutex
	// this thread already holds. What it posts lands in the emptied list, for the next Drain.
	std::vector<Entry> entries;
	{
		const std::scoped_lock lock{_mutex};
		entries.swap(_entries);
	}

	u32 run = 0;
	for (auto& [stopToken, task]: entries) {
		// Checked here, right before the call, on the thread that cancels: a job cancelled after its work finished -
		// its owner gone between the work and this frame - still never reaches its completion. And one task may
		// cancel a later one of the same Drain.
		if (stopToken.stop_requested())
			continue;

		task();
		++run;
	}

	return run;
}

u32 MainThreadQueue::GetCount() const {
	const std::scoped_lock lock{_mutex};
	return static_cast<u32>(_entries.size());
}

}
