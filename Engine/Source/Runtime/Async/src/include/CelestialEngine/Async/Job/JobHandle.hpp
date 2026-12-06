//
// Module: CelestialEngine/Engine/Source/Runtime/Async/Job
// File: JobHandle.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_ASYNC_JOB_JOBHANDLE_HPP
#define CE_ASYNC_JOB_JOBHANDLE_HPP

#include <stop_token>
#include <utility>


namespace CE::Async {

class JobSystem;

template <typename Result>
class Chain;

/**
 * @class JobHandle
 * @brief The caller's side of a job: dropping it cancels the job
 * @details Owns a std::stop_source whose token travels with the job. Cancel, or the destructor, requests the stop; the
 *			worker checks the token before running the work, and the main thread checks it again before running the
 *			completion. So a cancelled job never reaches its completion - which is what lets a completion capture
 *			`this` of the object holding the handle: the object dies, the handle dies with it, the completion is dropped.
 *
 *			The stop state is shared, not owned by the job system: the handle stays valid whatever the system's lifetime,
 *			and the system never has to look a job up to cancel it. Move-only, like the job it stands for.
 *
 *			Cancel on the main thread, the one that drains the MainThreadQueue: there the guarantee is exact - once Cancel
 *			returns, the completion will not run. It never stops work already running on a worker
 */
class JobHandle {
public:
	/**
	 * @brief An empty handle: stands for no job, cancelling it does nothing
	 */
	JobHandle() = default;

	JobHandle(const JobHandle&) = delete;
	JobHandle(JobHandle&&) noexcept = default;

	/**
	 * @brief Cancels the job: a handle that goes away takes its job with it
	 */
	~JobHandle() { Cancel(); }

private:
	// Only the job system makes a handle that stands for something: it is the one that gives the token to a job
	friend class JobSystem;

	template<typename Result>
	friend class Chain;

	/**
	 * @brief Called by the job system and by a chain only, with the source whose token went to the job
	 * @param source The source that stops the job
	 */
	explicit JobHandle(std::stop_source source) noexcept: _source(std::move(source)) {}

public:
	JobHandle operator = (const JobHandle&) = delete;

	/**
	 * @brief Cancels the job this handle stood for before taking the other one's: a handle never leaks a job
	 */
	JobHandle& operator = (JobHandle&& other) noexcept {
		if (this == &other)
			return *this;

		Cancel();
		_source = std::move(other._source);
		return *this;
	}

public:
	/**
	 * @brief Cancels the job: its completion will not be called
	 * @details Possible states:
	 *			- Still waiting: the worker skips it.
	 *			- Running: the work finishes, its result is dropped.
	 *			- Finished: the completion is dropped when the main thread reaches it.
	 *			- Delivered: nothing left to stop. The handle is empty afterwards
	 */
	void Cancel() noexcept {
		if (not _source.stop_possible())
			return;

		_source.request_stop();
		_source = std::stop_source{std::nostopstate};
	}

public:
	/**
	 * @brief True while the handle stands for a job, until Cancel or a move empties it
	 */
	[[nodiscard]] bool IsValid() const noexcept { return _source.stop_possible(); }

private:
	/// No stop state by default: std::stop_source{} would allocate one, for a handle that stands for nothing
	std::stop_source _source{std::nostopstate};
};

}

#endif //CE_ASYNC_JOB_JOBHANDLE_HPP
