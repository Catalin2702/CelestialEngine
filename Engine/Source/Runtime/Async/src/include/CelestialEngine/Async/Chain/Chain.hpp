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

#include "CelestialEngine/Async/Job/JobPriority.hpp"
#include "CelestialEngine/Async/MainThread/MainThreadQueue.hpp"

#include <expected>
#include <functional>
#include <stop_token>
#include <type_traits>
#include <utility>


namespace CE::Async {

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
 *			(&&-qualified): a chain is started once.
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

private:
	std::reference_wrapper<MainThreadQueue> _mainThreadQueue;
	JobPriority _priority;
	Launch _launch;
};

}

#endif //CE_ASYNC_CHAIN_CHAIN_HPP
