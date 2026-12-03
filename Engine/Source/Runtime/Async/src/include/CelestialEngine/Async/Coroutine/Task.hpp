//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Coroutine
// File: Task.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-03
//

#pragma once

#ifndef CE_ASYNC_COROUTINE_TASK_HPP
#define CE_ASYNC_COROUTINE_TASK_HPP

#include <coroutine>
#include <exception>
#include <utility>


namespace CE::Async {

/**
 * @class Task
 * @brief A coroutine that runs on the main thread, owned like a JobHandle: dropping it cancels it
 * @details The return type of a coroutine: a function that co_awaits. Calling it runs the body at once, up to its first
 *			co_await; from there each await hands work to a worker and the body goes on, back on the main thread, in the
 *			Drain that delivers the result. So the body itself never runs anywhere else, and may touch `this` and anything
 *			else the main thread owns.
 *
 *			The Task owns the coroutine's frame - its locals, its parameters and the awaiter it is waiting on - and
 *			destroys it in Cancel or in its destructor, finished or not. Destroying a frame that is waiting destroys
 *			the awaiter, whose JobHandle cancels the job: so the coroutine is never resumed, and its completion never
 *			reaches a frame that is gone.
 *
 *			Move-only, like the coroutine it stands for. Cancel it on the main thread, and never from inside its own
 *			coroutine: the frame would be destroyed while it runs.
 */
class [[nodiscard]] Task {
public:
	/**
	 * @struct promise_type
	 * @brief What the compiler asks of a coroutine returning Task: the name and the members are the language's
	 */
	struct promise_type {
		/// Called first, before the body: what the caller gets back.
		Task get_return_object() noexcept { return Task{std::coroutine_handle<promise_type>::from_promise(*this)}; }

		/// The body starts at once, on the caller's thread: nothing can resume it before the first co_await returns,
		/// since every resumption comes from the next Drain.
		// ReSharper disable once CppMemberFunctionMayBeStatic
		std::suspend_never initial_suspend() noexcept { return {}; }

		/// Stops at the end instead of freeing itself: the frame is the Task's, and the Task destroys it.
		// ReSharper disable once CppMemberFunctionMayBeStatic
		std::suspend_always final_suspend() noexcept { return {}; }

		// ReSharper disable once CppMemberFunctionMayBeStatic
		void return_void() noexcept {}

		/// An exception out of the body has nowhere to go: there is no caller waiting for it.
		// ReSharper disable once CppMemberFunctionMayBeStatic
		void unhandled_exception() noexcept { std::terminate(); }
	};

public:
	/// An empty task: stands for no coroutine, cancelling it does nothing.
	Task() = default;

	Task(const Task&) = delete;
	Task(Task&& other) noexcept: _coroutine(std::exchange(other._coroutine, {})) {}

	~Task() { Cancel(); }

private:
	explicit Task(const std::coroutine_handle<promise_type> coroutine) noexcept: _coroutine(coroutine) {}

public:
	Task& operator = (const Task&) = delete;
	Task& operator = (Task&& other) noexcept {
		if (this == &other)
			return *this;

		Cancel();
		_coroutine = std::exchange(other._coroutine, {});
		return *this;
	}

public:
	/**
	 * @brief Destroys the coroutine, wherever it is: nothing more of its body runs
	 * @details Waiting on a job: the awaiter's JobHandle cancels the job with it. Finished: only the frame is freed.
	 *			The task is empty afterwards.
	 */
	void Cancel() noexcept {
		if (not _coroutine)
			return;

		_coroutine.destroy();
		_coroutine = {};
	}

public:
	/// True while the task stands for a coroutine, finished or not, until Cancel or a move empties it
	[[nodiscard]] bool IsValid() const noexcept { return static_cast<bool>(_coroutine); }

	/// True once the body has reached its end (co_return, or the closing brace)
	[[nodiscard]] bool IsDone() const noexcept { return  _coroutine and _coroutine.done(); }

private:
	std::coroutine_handle<promise_type> _coroutine;
};

}

#endif //CE_ASYNC_COROUTINE_TASK_HPP
