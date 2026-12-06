//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Job
// File: JobSystem.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_ASYNC_JOB_JOBSYSTEM_HPP
#define CE_ASYNC_JOB_JOBSYSTEM_HPP

#include "JobHandle.hpp"
#include "JobPriority.hpp"
#include "CelestialEngine/Async/Chain/Chain.hpp"
#include "CelestialEngine/Async/Coroutine/Awaiter.hpp"
#include "CelestialEngine/Async/MainThread/MainThreadQueue.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <concepts>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>


namespace CE::Async {

/**
 * @concept CompletionFor
 * @brief What can receive a job's result on the main thread: called with the result, or with nothing for a void job
 */
template <typename Completion, typename Result>
concept CompletionFor = (std::is_void_v<Result> and std::invocable<Completion&>) or (not std::is_void_v<Result> and std::invocable<Completion&, Result>);

/**
 * @class JobSystem
 * @brief Runs work on a fixed set of worker threads and hands the results back on the main thread
 * @details Submit queues a job and returns at once. A worker takes the most urgent waiting job and runs its work; the
 *			result goes, with the completion, to the MainThreadQueue, which the application drains twice a frame. So the
 *			slow part runs away from the frame, while everything the completion does happens on the thread that owns
 *			the objects it touches, with no lock of its own.
 *
 *			Knows nothing of what the work is. Work that waits (a disk, a socket) goes to a job system of its own -
 *			IO::AsyncFileReader has one - or it would hold the workers that computation is queued for.
 *
 *			Destroying the system stops the workers after the job each one is running, and drops every job still
 *			waiting without running it
 */
class CE_ASYNC_API JobSystem {
public:
	/**
	 * @param workerCount The threads running jobs in parallel: at least one
	 * @param mainThreadQueue Where completions go; must outlive the system, since the workers post to it until they stop
	 */
	JobSystem(u32 workerCount, MainThreadQueue& mainThreadQueue);

	JobSystem(const JobSystem&) = delete;
	JobSystem(JobSystem&&) noexcept = delete;

	/**
	 * @brief Drops the jobs still waiting, lets the running ones finish and joins every worker
	 */
	~JobSystem();

public:
	JobSystem& operator = (const JobSystem&) = delete;
	JobSystem& operator = (JobSystem&&) noexcept = delete;

public:
	/**
	 * @brief Queues work for a worker, and its completion for the main thread
	 * @param priority Where the job goes among the waiting ones
	 * @param work Run once on a worker. It must not throw, and must capture by value what it reads: Cancel cannot stop
	 *		  work already running, so a `this` captured here may be gone when it runs. Copyable, as std::function wants
	 * @param completion Run once on the main thread with the work's result (with nothing if the work returns void),
	 *		  unless the job was cancelled. May capture `this` of whoever holds the handle. Copyable as well
	 * @return JobHandle The job's handle: keep it as long as the result is wanted, since dropping it cancels the job
	 */
	template <std::invocable Work, typename Completion>
	requires CompletionFor<Completion, std::invoke_result_t<Work&>>
	[[nodiscard]] JobHandle Submit(const JobPriority priority, Work work, Completion completion) {
		using Result = std::invoke_result_t<Work&>;

		// Type erasure: whatever Work and Completion are, the queue holds one kind of job - a function that runs on the
		// worker, given the job's stop token, and posts its own completion. The result's type stays in here
		return _Enqueue(priority,
			[&mainThreadQueue = _mainThreadQueue.get(), work = std::move(work), completion = std::move(completion)]
			(const std::stop_token& stopToken) mutable {
				if constexpr (std::is_void_v<Result>) {
					work();
					mainThreadQueue.Post(std::move(completion), stopToken);
				}
				else {
					mainThreadQueue.Post([completion = std::move(completion), result = work()] mutable {
						completion(std::move(result));
					}, stopToken);
				}
			}
		);
	}

	/**
	 * @brief Submit for a coroutine: co_await it to run the work on a worker and get its result back on the main thread
	 * @param priority As for Submit
	 * @param work As for Submit: run on a worker, so it must capture by value what it reads, and never `this`
	 * @return Awaiter The job, not started yet: it starts when the coroutine co_awaits it, and the co_await gives the
	 *		   work's result. Destroying the coroutine while it waits cancels the job
	 */
	template <std::invocable Work>
	[[nodiscard]] Awaiter<std::invoke_result_t<Work&>> Run(const JobPriority priority, Work work) {
		using Result = std::invoke_result_t<Work&>;

		return Awaiter<Result>{[this, priority, work = std::move(work)](typename Awaiter<Result>::Completion completion) mutable {
			return Submit(priority, std::move(work), std::move(completion));
		}};
	}

	/**
	 * @brief The first step of a Chain: work for a worker of this system, not started yet
	 * @param priority Where every step of the chain goes among the waiting jobs
	 * @param work As for Submit: run on a worker, so it must capture by value what it reads, and never `this`
	 * @return Chain A chain of one step: add more with Then and Catch, start it with Start or co_await. The system must
	 *		   outlive the chain's start, as it must outlive any job
	 */
	template <std::invocable Work>
	[[nodiscard]] Chain<std::invoke_result_t<Work&>> Defer(const JobPriority priority, Work work) {
		using Result = std::invoke_result_t<Work&>;

		return Chain<Result>{_mainThreadQueue.get(), priority,
			[this, priority, work = std::move(work)](const std::stop_token& stopToken, typename Chain<Result>::Next next) mutable {
				// The chain's token, not one of the job's own: cancelling the chain skips this step as well
				_Enqueue(priority, stopToken, [work = std::move(work), next = std::move(next)](const std::stop_token&) mutable {
					next(work());
				});
			}
		};
	}

	/**
	 * @brief Stops the workers from starting new jobs; the ones already running finish
	 * @details For queueing a batch: while paused the jobs only pile up, and on Resume the workers take them in
	 *			priority order - instead of the first one in the batch starting before the urgent ones arrived
	 */
	void Pause();

	/**
	 * @brief Lets the workers take jobs again
	 */
	void Resume();

	/**
	 * @brief The jobs not finished yet: waiting, or running right now
	 * @details Finished jobs whose completion waits in the MainThreadQueue are not counted
	 */
	[[nodiscard]] u32 GetPendingCount() const;

private:
	/// What the queue holds: runs on a worker, given the job's stop token to post the completion with
	using Job = std::function<void(const std::stop_token&)>;

	struct Request {
		JobPriority priority = JobPriority::Normal;
		u64 sequence = 0; ///< Arrival order, to keep jobs of one priority first come, first served
		std::stop_token stopToken;
		Job job;
	};

	/**
	 * @brief The heap's order: true when a is served after b
	 * @details The standard heap functions keep the largest element at the front, so "smaller" has to mean "later":
	 *			a lower priority, or - at the same priority - a later arrival
	 */
	struct ServedAfter {
		/**
		 * @brief Whether a is served after b
		 * @param a The first request
		 * @param b The second request
		 * @return bool True when a has a lower priority or, at the same priority, arrived later
		 */
		bool operator()(const Request& a, const Request& b) const;
	};

private:
	/**
	 * @brief The non-template half of Submit: queues the job and gives back its handle
	 */
	JobHandle _Enqueue(JobPriority priority, Job job);

	/**
	 * @brief The overload for a token someone else owns: a chain's, shared by all of its steps, so there is no handle
	 *			to give back
	 * @param priority The job's priority
	 * @param stopToken The token the job is skipped by
	 * @param job The job
	 */
	void _Enqueue(JobPriority priority, std::stop_token stopToken, Job job);

	/**
	 * @brief One worker's life: wait for a job, run it - until the system stops it
	 */
	void _WorkerLoop(const std::stop_token& stopToken);

private:
	friend void Detail::EnqueueStep(JobSystem& jobSystem, JobPriority priority, std::stop_token stopToken, std::function<void()> step);

private:
	std::reference_wrapper<MainThreadQueue> _mainThreadQueue;

	mutable std::mutex _mutex; ///< Guards everything below except the workers
	std::condition_variable_any _wakeUp; ///< A job arrived, the system resumed, or it is stopping

	std::vector<Request> _queue; ///< A heap ordered by ServedAfter: the next job to run is at the front
	u64 _nextSequence = 0;
	u32 _running = 0; ///< Jobs a worker has taken and is running
	bool _paused = false;

	/// Last on purpose: members are built in order and destroyed in reverse, so the workers start once the queue, the
	/// mutex and the condition variable exist, and are joined while those are all still alive
	std::vector<std::jthread> _workers;
};

}

#endif //CE_ASYNC_JOB_JOBSYSTEM_HPP
