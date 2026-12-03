//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Coroutine
// File: TaskScope.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-03
//

#include "CelestialEngine/Async/Coroutine/TaskScope.hpp"

#include <cassert>


namespace CE::Async {

void Detail::OnScopedTaskFinished(TaskScope& scope, const u32 slot) noexcept {
	scope._Remove(slot);
}

TaskScope::~TaskScope() {
	CancelAll();
}

void TaskScope::Spawn(Task task) {
	assert(task.IsValid() and "TaskScope::Spawn: An empty task has no coroutine to own!");

	// Finished during the call, before the scope could register itself: there is nothing left to own.
	if (task.IsDone())
		return;

	auto& [scope, slot] = task._coroutine.promise();
	scope = this;
	slot = static_cast<u32>(_tasks.size());
	_tasks.push_back(std::move(task));
}

void TaskScope::CancelAll() noexcept {
	// Taken out first: destroying a frame runs its locals' destructors, and whatever they do to the scope finds it in
	// a consistent, empty state.
	std::vector<Task> tasks;
	tasks.swap(_tasks);
}

void TaskScope::_Remove(u32 slot) noexcept {
	assert(slot < _tasks.size() and "TaskScope::_Remove: The slot is not one of the scope's!");

	// Out of the vector first, destroyed last: the vector is consistent again before the frame goes.
	const Task finished = std::move(_tasks[slot]);

	if (const u32 last = static_cast<u32>(_tasks.size()) - 1; slot != last) {
		_tasks[slot] = std::move(_tasks[last]);
		_tasks[slot]._coroutine.promise().slot = slot;
	}
	_tasks.pop_back();
}

}
