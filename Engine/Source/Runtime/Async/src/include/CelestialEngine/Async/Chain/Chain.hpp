//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Chain
// File: Chain.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_ASYNC_CHAIN_CHAIN_HPP
#define CE_ASYNC_CHAIN_CHAIN_HPP

#include "CelestialEngine/Async/Coroutine/Awaiter.hpp"
#include "CelestialEngine/Async/Job/JobHandle.hpp"
#include "CelestialEngine/Async/Job/JobPriority.hpp"
#include "CelestialEngine/Async/MainThread/MainThreadQueue.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"

#include <cassert>
#include <expected>
#include <functional>
#include <stop_token>
#include <type_traits>
#include <utility>
#include <vector>


namespace CE::Async {

class JobSystem;

template <typename Result>
class Chain;

namespace Detail {

/**
 * @brief Queues one step of a chain on a job system, under the chain's stop token
 * @details Defined with JobSystem: this header only knows the system by name, since JobSystem.hpp includes it for
 *			Defer. A token already stopped queues nothing: the chain was cancelled, the step would only be skipped
 */
CE_ASYNC_API void EnqueueStep(JobSystem& jobSystem, JobPriority priority, std::stop_token stopToken, std::function<void()> step);

template <typename Type>
inline constexpr bool IsExpected = false;

template <typename Value, typename Error>
inline constexpr bool IsExpected<std::expected<Value, Error>> = true;

/// What a Then step makes of the chain: a step returning an expected of the same error replaces it (and_then), a step
/// returning anything else has its value wrapped (transform)
template <typename Returned, typename Error>
struct ThenResultOf {
	using Type = std::expected<Returned, Error>;
};

template <typename Value, typename Error>
struct ThenResultOf<std::expected<Value, Error>, Error> {
	using Type = std::expected<Value, Error>;
};

/// False only for a step returning an std::expected of another error, which Then cannot merge into the chain's
template <typename Returned, typename Error>
inline constexpr bool KeepsError = true;

template <typename Value, typename Other, typename Error>
inline constexpr bool KeepsError<std::expected<Value, Other>, Error> = std::same_as<Other, Error>;

}

/**
 * @concept ExpectedResult
 * @brief A chain whose value can fail: what Then and Catch work on
 */
template <typename Result>
concept ExpectedResult = Detail::IsExpected<Result> and not std::is_void_v<typename Result::value_type>;

/**
 * @brief Declared here so that Chain can befriend it; defined, and documented, in WhenAll.hpp
 */
template <typename Result>
[[nodiscard]] Chain<std::vector<Result>> WhenAll(std::vector<Chain<Result>> chains);

/**
 * @class Chain
 * @brief Steps that run one after the other on the workers, with only the last result coming back to the main thread
 * @details A promise-style continuation: JobSystem::Defer makes the first step, Then and Catch add the next ones, and
 *			each step is queued by the worker that finished the one before - so going from one step to the next costs a
 *			trip through a job queue, not a frame. Only the final value is posted to the MainThreadQueue: one Drain for
 *			the whole chain, where a coroutine co_awaiting each step would wait for one Drain per step.
 *
 *			Lazy: building it starts nothing. Start, or a co_await, starts it; until then it is only a description.
 *
 *			One std::stop_source for the whole chain, whose JobHandle Start returns: every step is queued with its
 *			token, so cancelling skips the step that is waiting and keeps the later ones from ever being queued.
 *
 *			Every step is a lambda that runs on a worker: it captures by value what it reads, and never `this`.
 *
 *			Copyable, because std::function wants what it holds to be; but Then, Catch, Start and co_await consume it
 *			(&&-qualified): a chain is started once
 */
template <typename Result>
class [[nodiscard]] Chain {
	static_assert(not std::is_void_v<Result>, "Chain: A chain hands a value from step to step, and void is none!");

public:
	/// Called with the value of the steps so far, on the worker that produced it
	using Next = std::function<void(Result)>;

	/// Starts the steps so far under the given stop token; the last of them calls next
	using Launch = std::function<void(const std::stop_token&, Next)>;

	/// What Start calls on the main thread with the final value
	using Completion = std::function<void(Result)>;

public:
	/**
	 * @param mainThreadQueue Where Start posts the final value
	 * @param priority The priority of every step: the chain is one request, made once
	 * @param launch How to start the steps so far; JobSystem::Defer, Then, Catch and WhenAll build it
	 */
	Chain(MainThreadQueue& mainThreadQueue, const JobPriority priority, Launch launch):
		_mainThreadQueue(mainThreadQueue), _priority(priority), _launch(std::move(launch)) {}

public:
	/**
	 * @brief Adds a step for the value: run on a worker of jobSystem, skipped when the chain carries an error
	 * @param jobSystem Where the step runs; the chain may change system from one step to the next (read, then decode)
	 * @param step Called with the value. Returning an std::expected of the same error replaces the chain's (and_then);
	 *		  returning anything else becomes the new value (transform). Captures by value, never `this`
	 * @return Chain The chain with the step at its end
	 */
	template <typename Step>
	requires ExpectedResult<Result> and std::invocable<Step&, typename Result::value_type>
	[[nodiscard]] auto Then(JobSystem& jobSystem, Step step) && {
		using Value = Result::value_type;
		using Error = Result::error_type;
		using Returned = std::invoke_result_t<Step&, Value>;
		using NextResult = Detail::ThenResultOf<Returned, Error>::Type;

		static_assert(Detail::KeepsError<Returned, Error>, "Chain::Then: A step returning an std::expected must keep the chain's error type!");

		return Chain<NextResult>{_mainThreadQueue, _priority,
			[launch = std::move(_launch), &jobSystem, priority = _priority, step = std::move(step)]
			(const std::stop_token& stopToken, typename Chain<NextResult>::Next next) mutable {
				launch(stopToken, [&jobSystem, priority, stopToken, step = std::move(step), next = std::move(next)](Result result) mutable {
					// An error skips the step: handed on right here, on the worker that produced it, with no queueing
					if (not result) {
						next(NextResult{std::unexpect, std::move(result).error()});
						return;
					}

					Detail::EnqueueStep(jobSystem, priority, stopToken,
						[step = std::move(step), value = std::move(*result), next = std::move(next)] mutable {
							if constexpr (Detail::IsExpected<Returned>)
								next(step(std::move(value)));
							else
								next(NextResult{step(std::move(value))});
						}
					);
				});
			}
		};
	}

	/**
	 * @brief Adds a step for the error: run on a worker of jobSystem, skipped when the chain carries a value
	 * @param jobSystem Where the handler runs
	 * @param handler Called with the error; returns the chain's own std::expected - a value to recover with (a fallback
	 *		  texture), or an error to hand on. Captures by value, never `this`
	 * @return Chain The chain with the handler at its end; same type, since recovering keeps the value's type
	 */
	template <typename Handler>
	requires ExpectedResult<Result> and
		std::invocable<Handler&, typename Result::type_error> and
		std::same_as<std::invoke_result_t<Handler&, typename Result::type_error>, Result>
	[[nodiscard]] Chain Catch(JobSystem& jobSystem, Handler handler) && {
		return Chain{
			_mainThreadQueue, _priority,
			[launch = std::move(_launch), &jobSystem, priority = _priority, handler = std::move(handler)]
			(const std::stop_token& stopToken, Next next) mutable {
				launch(stopToken, [&jobSystem, priority, stopToken, handler = std::move(handler), next = std::move(next)](Result result) mutable {
					// A value skips the handler, as an error skips Then
					if (result) {
						next(std::move(result));
						return;
					}

					Detail::EnqueueStep(jobSystem, priority, stopToken,
						[handler = std::move(handler), error = std::move(result).error(), next = std::move(next)] mutable {
							next(handler(std::move(error)));
						}
					);
				});
			}
		};
	}

	/**
	 * @brief Starts the chain: its first step is queued now, its final value reaches completion on the main thread
	 * @param completion Called once, in a Drain, unless the chain was cancelled; must not be empty
	 * @return JobHandle The whole chain's handle: dropping it cancels whichever step is waiting, and the rest never run
	 */
	[[nodiscard]] JobHandle Start(Completion completion) && {
		assert(completion and "Chain::Start: A chain without a completion delivers nothing!");

		// The source stays with the handle, every step, and the final post, get its token
		std::stop_source source;

		_launch(source.get_token(),
			[&mainThreadQueue = _mainThreadQueue.get(), stopToken = source.get_token(), completion = std::move(completion)](Result result) mutable {
				mainThreadQueue.Post([completion = std::move(completion), result = std::move(result)] mutable {
					completion(std::move(result));
				}, stopToken);
			}
		);

		return JobHandle{std::move(source)};
	}

	/**
	 * @brief Makes the chain awaitable: co_await gives the final value, in the Drain that delivers it
	 * @details Start behind an Awaiter: the awaiter keeps the chain's JobHandle in the coroutine's frame, so destroying
	 *			the Task cancels the whole chain
	 */
	Awaiter<Result> operator co_await () && {
		return Awaiter<Result>{[chain = std::move(*this)](typename Awaiter<Result>::Completion completion) mutable {
			return std::move(chain).Start(std::move(completion));
		}};
	}

private:
	template <typename Other>
	friend Chain<std::vector<Other>> WhenAll(std::vector<Chain<Other>> chains);

private:
	std::reference_wrapper<MainThreadQueue> _mainThreadQueue;
	JobPriority _priority;
	Launch _launch;
};

}

#endif //CE_ASYNC_CHAIN_CHAIN_HPP
