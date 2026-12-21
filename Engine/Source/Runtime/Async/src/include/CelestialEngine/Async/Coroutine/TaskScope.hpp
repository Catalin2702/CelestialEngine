//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Coroutine
// File: TaskScope.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-22
//

#pragma once

#ifndef CE_ASYNC_COROUTINE_TASKSCOPE_HPP
#define CE_ASYNC_COROUTINE_TASKSCOPE_HPP

#include "CelestialEngine/Async/Coroutine/Task.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <vector>


namespace CE::Async {

/**
 * @class TaskScope
 * @brief Owns any number of running tasks, and cancels every one still running when it goes away
 * @details Structured concurrency, as std::execution's counting_scope or folly's AsyncScope: a task spawned into a
 *			scope cannot outlive it, so an object that keeps its loads in a scope member can never be reached by one of
 *			them after it is gone. One member however many loads, instead of a Task per load.
 *
 *			A task that finishes leaves the scope at once - its final suspend tells the scope, which destroys the frame
 *			there and fills the slot with the last task (swap and pop, O(1)) - so the scope holds only running tasks,
 *			with no polling and no garbage.
 *
 *			Main thread only, like the tasks. Not movable: every task in it points at it. Never cancel it from a task it
 *			owns: that task's frame would be destroyed while it runs
 */
class CE_ASYNC_API TaskScope {
public:
	TaskScope() = default;

	TaskScope(const TaskScope&) = delete;
	TaskScope(TaskScope&&) noexcept = delete;

	/**
	 * @brief Cancels every task still running
	 */
	~TaskScope();

public:
	TaskScope& operator = (const TaskScope&) = delete;
	TaskScope& operator = (TaskScope&&) noexcept = delete;

public:
	/**
	 * @brief Takes ownership of a task: from here the scope cancels it, unless it finishes first
	 * @param task A task straight from its coroutine call. One that already finished (it never awaited) is freed at once
	 */
	void Spawn(Task task);

	/**
	 * @brief Cancels every task the scope owns: their frames are destroyed, the jobs they wait on cancelled
	 */
	void CancelAll() noexcept;

public:
	/**
	 * @brief The tasks still running: a finished one has already left the scope
	 */
	[[nodiscard]] u32 GetCount() const noexcept { return static_cast<u32>(_tasks.size()); }

	/**
	 * @brief Whether no task is running in the scope
	 * @return bool True when every task has finished or been cancelled
	 */
	[[nodiscard]] bool IsEmpty() const noexcept { return _tasks.empty(); }

private:
	friend void Detail::OnScopedTaskFinished(TaskScope& scope, u32 slot) noexcept;

	/**
	 * @brief Destroys the finished task in the slot, moving the last task into it
	 */
	void _Remove(u32 slot) noexcept;

private:
	std::vector<Task> _tasks; ///< Running tasks only; each one's promise knows its index here
};

}

#endif //CE_ASYNC_COROUTINE_TASKSCOPE_HPP
