//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Coroutine
// File: Awaiter.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_ASYNC_COROUTINE_AWAITER_HPP
#define CE_ASYNC_COROUTINE_AWAITER_HPP

#include "CelestialEngine/Async/Job/JobHandle.hpp"

#include <coroutine>
#include <functional>
#include <optional>
#include <type_traits>
#include <utility>


namespace CE::Async {

namespace Detail {
/// The completion of an operation giving a Result: called with it. A specialisation, not std::conditional_t: that would
/// also form std::function<void(void)> for a void Result, which is ill-formed even in the branch it does not pick
template <typename Result>
struct CompletionOf {
	using Type = std::function<void(Result)>;
};

/// The completion of an operation giving nothing: called with nothing
template <>
struct CompletionOf<void> {
	using Type = std::function<void()>;
};

}

/**
 * @class Awaiter
 * @brief Turns an operation that reports through a completion into something a Task can co_await
 * @details Every asynchronous operation of the engine has the same shape: it is started with a completion, returns a
 *			JobHandle, and calls the completion on the main thread. The awaiter is given how to start one (Start), and
 *			starts it when the coroutine suspends, with a completion that stores the result and resumes the coroutine.
 *
 *			It lives in the coroutine's frame for as long as the coroutine waits, and keeps the JobHandle there: so the
 *			Task that destroys the frame cancels the operation too.
 *
 *			Neither copyable nor movable: once started, its completion points at it
 */
template <typename Result>
class [[nodiscard]] Awaiter {
public:
	/// What the operation calls on the main thread: with the result, or with nothing when there is none
	using Completion = Detail::CompletionOf<Result>::Type;

	/// Starts the operation with the given completion and returns its handle
	using Start = std::function<JobHandle(Completion)>;

public:
	/**
	 * @brief Keeps the operation, without starting it: it starts in await_suspend
	 * @param start Starts the operation with the completion it is given and returns its handle
	 */
	explicit Awaiter(Start start): _start(std::move(start)) {}

	Awaiter(const Awaiter&) = delete;
	Awaiter(Awaiter&&) noexcept = delete;

	~Awaiter() = default;

public:
	Awaiter& operator = (const Awaiter&) = delete;
	Awaiter& operator = (Awaiter&&) noexcept = delete;

public:
	/**
	 * @brief Never ready before it starts: the operation always goes through a worker and the next Drain
	 */
	// ReSharper disable once CppMemberFunctionMayBeStatic
	[[nodiscard]] bool await_ready() const noexcept { return  false; }

	/**
	 * @brief Starts the operation; the coroutine is already suspended when this runs
	 * @details The completion runs in a later Drain, on this same thread, so it can never resume the coroutine before
	 *			this returns - which is what makes resuming from a completion safe
	 */
	void await_suspend(const std::coroutine_handle<> coroutine) {
		if constexpr (std::is_void_v<Result>) {
			_jobHandle = _start([coroutine] { coroutine.resume(); });
		}
		else {
			// The result first, then the resume: resuming may end the co_await and destroy this awaiter, so nothing
			// after resume() may touch it
			_jobHandle = _start([this, coroutine](Result result) {
				_result.emplace(std::move(result));
				coroutine.resume();
			});
		}
	}

	/**
	 * @brief The value of the co_await expression, on the main thread
	 */
	Result await_resume() {
		if constexpr (std::is_void_v<Result>)
			return;
		else
			return std::move(*_result);
	}

private:
	/// The storage of a void result: nothing
	struct NoResult {};

private:
	Start _start;
	JobHandle _jobHandle; ///< Cancels the operation when the frame holding this awaiter is destroyed
	[[no_unique_address]] std::conditional_t<std::is_void_v<Result>, NoResult, std::optional<Result>> _result;
};

}

#endif //CE_ASYNC_COROUTINE_AWAITER_HPP
