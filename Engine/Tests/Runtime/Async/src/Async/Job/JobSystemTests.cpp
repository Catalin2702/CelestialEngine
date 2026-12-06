//
// Module: CelestialEngine/Engine/Tests/Runtime/Async/Job
// File: JobSystemTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#include <CelestialEngine/Async/Job/JobSystem.hpp>
#include <CelestialEngine/Async/MainThread/MainThreadQueue.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <thread>
#include <vector>

using CE::Async::JobHandle;
using CE::Async::JobPriority;
using CE::Async::JobSystem;
using CE::Async::MainThreadQueue;

namespace {

/// Long enough for a loaded CI machine, short enough that a hang fails the test instead of the job
constexpr auto Timeout = std::chrono::seconds(5);

/**
 * @brief Test fixture for JobSystem
 * @details Owns the MainThreadQueue the completions go to - declared in the test, before the system, so it outlives it as
 *			the application's does. The system is not part of the fixture: each test builds the one it needs (one
 *			worker, to make the order observable, or paused, to queue a batch)
 */
class JobSystemTest: public ::testing::Test {
protected:
	/**
	 * @brief Drains until the condition holds, as the main loop would once a frame
	 * @return bool False when it did not hold within the timeout
	 */
	bool DrainUntil(const std::function<bool()>& condition) {
		const auto deadline = std::chrono::steady_clock::now() + Timeout;
		while (not condition()) {
			if (std::chrono::steady_clock::now() > deadline)
				return false;
			_queue.Drain();
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		return true;
	}

	/**
	 * @brief Waits until the workers have run everything queued, without draining anything
	 */
	static bool WaitUntilRun(const JobSystem& jobs) {
		const auto deadline = std::chrono::steady_clock::now() + Timeout;
		while (jobs.GetPendingCount() != 0) {
			if (std::chrono::steady_clock::now() > deadline)
				return false;
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		return true;
	}

	/**
	 * @brief Waits until the flag is raised, for a worker to reach a point of its work
	 */
	static bool WaitFor(const std::atomic<bool>& flag) {
		const auto deadline = std::chrono::steady_clock::now() + Timeout;
		while (not flag.load()) {
			if (std::chrono::steady_clock::now() > deadline)
				return false;
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		return true;
	}

protected:
	MainThreadQueue _queue;
};

}

// ============================================================================
// Submit Tests
// ============================================================================

/**
 * @brief Test that a job's result reaches its completion
 */
TEST_F(JobSystemTest, Submit_DeliversTheResult) {
	JobSystem jobs{1, _queue};

	std::optional<int> received;
	const auto handle = jobs.Submit(JobPriority::Normal, [] { return 6 * 7; }, [&](const int result) { received = result; });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received.has_value());
	EXPECT_EQ(*received, 42);
}

/**
 * @brief Test that work returning nothing has a completion taking nothing
 */
TEST_F(JobSystemTest, Submit_VoidWork_CallsTheCompletionWithNothing) {
	JobSystem jobs{1, _queue};

	std::atomic<bool> worked = false;
	bool completed = false;
	const auto handle = jobs.Submit(JobPriority::Normal, [&] { worked = true; }, [&] { completed = true; });

	ASSERT_TRUE(DrainUntil([&] { return completed; }));
	EXPECT_TRUE(worked.load());
}

/**
 * @brief Test that the work runs on a worker and the completion on the draining thread, only once it drains
 * @details The whole point of the class: the worker computes, the main thread receives. Nothing is called on this
 *			thread until the drain, however long ago the work finished
 */
TEST_F(JobSystemTest, Threads_WorkOnAWorker_CompletionOnTheDrainingThread) {
	JobSystem jobs{1, _queue};

	std::optional<std::thread::id> completedOn;
	const auto handle = jobs.Submit(JobPriority::Normal,
		[] { return std::this_thread::get_id(); },
		[&](const std::thread::id workedOn) {
			EXPECT_NE(workedOn, std::this_thread::get_id());
			completedOn = std::this_thread::get_id();
		});

	ASSERT_TRUE(WaitUntilRun(jobs));
	EXPECT_FALSE(completedOn.has_value());

	EXPECT_EQ(_queue.Drain(), 1u);
	ASSERT_TRUE(completedOn.has_value());
	EXPECT_EQ(*completedOn, std::this_thread::get_id());
}

/**
 * @brief Test that a completion runs once: a second drain has nothing left to deliver
 */
TEST_F(JobSystemTest, Completion_RunsOnce) {
	JobSystem jobs{1, _queue};

	int calls = 0;
	const auto handle = jobs.Submit(JobPriority::Normal, [] { return 0; }, [&](int) { ++calls; });

	ASSERT_TRUE(WaitUntilRun(jobs));
	_queue.Drain();
	_queue.Drain();

	EXPECT_EQ(calls, 1);
}

/**
 * @brief Test that a completion may submit the next stage, as a load chains a read and a decode
 */
TEST_F(JobSystemTest, Completion_CanSubmitTheNextJob) {
	JobSystem jobs{1, _queue};

	JobHandle handle;
	std::optional<std::string> received;
	handle = jobs.Submit(JobPriority::Normal, [] { return 21; }, [&](const int half) {
		handle = jobs.Submit(JobPriority::Normal, [half] { return std::to_string(half * 2); }, [&](std::string text) {
			received = std::move(text);
		});
	});

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received.has_value());
	EXPECT_EQ(*received, "42");
}

// ============================================================================
// Priority Tests
// ============================================================================

/**
 * @brief Test that the jobs queued together run most urgent first, and in arrival order within a priority
 * @details Paused, so the four are all waiting before the worker takes any; one worker, so the completions arrive in
 *			the order the jobs ran
 */
TEST_F(JobSystemTest, Priority_UrgentFirst_ThenArrivalOrder) {
	JobSystem jobs{1, _queue};
	jobs.Pause();

	// Each job returns its name and each completion records it: the order of the list is the order of the work
	std::vector<std::string> order;
	const auto record = [&](std::string name) { order.push_back(std::move(name)); };

	std::vector<JobHandle> handles;
	handles.push_back(jobs.Submit(JobPriority::Low, [] { return std::string{"A"}; }, record));
	handles.push_back(jobs.Submit(JobPriority::Normal, [] { return std::string{"B"}; }, record));
	handles.push_back(jobs.Submit(JobPriority::High, [] { return std::string{"C"}; }, record));
	handles.push_back(jobs.Submit(JobPriority::Normal, [] { return std::string{"D"}; }, record));

	EXPECT_EQ(jobs.GetPendingCount(), 4u);
	jobs.Resume();

	ASSERT_TRUE(DrainUntil([&] { return order.size() == 4; }));
	EXPECT_EQ(order, (std::vector<std::string>{"C", "B", "D", "A"}));
}

/**
 * @brief Test that a paused system starts nothing, and that Resume lets the waiting jobs go
 */
TEST_F(JobSystemTest, Pause_HoldsTheQueue_UntilResume) {
	JobSystem jobs{1, _queue};
	jobs.Pause();

	std::atomic<bool> worked = false;
	bool completed = false;
	const auto handle = jobs.Submit(JobPriority::High, [&] { worked = true; }, [&] { completed = true; });

	std::this_thread::sleep_for(std::chrono::milliseconds(20));
	EXPECT_FALSE(worked.load());
	EXPECT_EQ(_queue.Drain(), 0u);
	EXPECT_EQ(jobs.GetPendingCount(), 1u);

	jobs.Resume();
	ASSERT_TRUE(DrainUntil([&] { return completed; }));
}

// ============================================================================
// Cancellation Tests
// ============================================================================

/**
 * @brief Test that a job cancelled while it waits is never run, and never delivered
 * @details B is queued after the cancelled A, at a lower priority, on the only worker: once B is delivered, A has
 *			certainly been taken - and skipped
 */
TEST_F(JobSystemTest, Cancel_BeforeTheWork_SkipsWorkAndCompletion) {
	JobSystem jobs{1, _queue};
	jobs.Pause();

	std::atomic<bool> cancelledWorked = false;
	bool cancelledCompleted = false;
	bool otherCompleted = false;
	auto cancelled = jobs.Submit(JobPriority::High, [&] { cancelledWorked = true; }, [&] { cancelledCompleted = true; });
	const auto other = jobs.Submit(JobPriority::Low, [] {}, [&] { otherCompleted = true; });

	cancelled.Cancel();
	EXPECT_FALSE(cancelled.IsValid());
	jobs.Resume();

	ASSERT_TRUE(DrainUntil([&] { return otherCompleted; }));
	EXPECT_FALSE(cancelledWorked.load());
	EXPECT_FALSE(cancelledCompleted);
}

/**
 * @brief Test that a job cancelled after its work finished, before the drain, is not delivered either
 * @details The case of an owner that goes away between the work and the next frame: the result exists, the completion
 *			would reach a dead object
 */
TEST_F(JobSystemTest, Cancel_AfterTheWork_SkipsTheCompletion) {
	JobSystem jobs{1, _queue};

	bool completed = false;
	auto handle = jobs.Submit(JobPriority::Normal, [] { return 1; }, [&](int) { completed = true; });

	ASSERT_TRUE(WaitUntilRun(jobs));
	handle.Cancel();

	EXPECT_EQ(_queue.Drain(), 0u);
	EXPECT_FALSE(completed);
}

/**
 * @brief Test that cancelling a job whose work is running lets the work finish but drops the completion
 * @details Cancellation never interrupts work - which is why work must not capture `this`
 */
TEST_F(JobSystemTest, Cancel_WhileRunning_TheWorkFinishes_TheCompletionIsDropped) {
	JobSystem jobs{1, _queue};

	std::atomic<bool> started = false;
	std::atomic<bool> released = false;
	std::atomic<bool> finished = false;
	bool completed = false;
	auto handle = jobs.Submit(JobPriority::Normal,
		[&] {
			started = true;
			while (not released.load())
				std::this_thread::sleep_for(std::chrono::milliseconds(1));
			finished = true;
		},
		[&] { completed = true; });

	ASSERT_TRUE(WaitFor(started));
	handle.Cancel();
	released = true;

	ASSERT_TRUE(WaitUntilRun(jobs));
	EXPECT_TRUE(finished.load());
	EXPECT_EQ(_queue.Drain(), 0u);
	EXPECT_FALSE(completed);
}

/**
 * @brief Test that dropping the handle cancels the job
 */
TEST_F(JobSystemTest, Handle_Destroyed_CancelsTheJob) {
	JobSystem jobs{1, _queue};

	bool completed = false;
	{
		const auto handle = jobs.Submit(JobPriority::Normal, [] {}, [&] { completed = true; });
	}

	ASSERT_TRUE(WaitUntilRun(jobs));
	EXPECT_EQ(_queue.Drain(), 0u);
	EXPECT_FALSE(completed);
}

/**
 * @brief Test that moving the handle keeps the job alive: only the handle's last owner cancels
 */
TEST_F(JobSystemTest, Handle_Moved_KeepsTheJob) {
	JobSystem jobs{1, _queue};

	bool completed = false;
	JobHandle kept;
	{
		auto handle = jobs.Submit(JobPriority::Normal, [] {}, [&] { completed = true; });
		kept = std::move(handle);
	}

	EXPECT_TRUE(kept.IsValid());
	ASSERT_TRUE(DrainUntil([&] { return completed; }));
}

/**
 * @brief Test that assigning a new job to a handle cancels the job it held
 */
TEST_F(JobSystemTest, Handle_Reassigned_CancelsTheOldJob) {
	JobSystem jobs{1, _queue};

	bool oldCompleted = false;
	bool newCompleted = false;
	auto handle = jobs.Submit(JobPriority::Normal, [] {}, [&] { oldCompleted = true; });
	handle = jobs.Submit(JobPriority::Normal, [] {}, [&] { newCompleted = true; });

	ASSERT_TRUE(DrainUntil([&] { return newCompleted; }));
	ASSERT_TRUE(WaitUntilRun(jobs));
	_queue.Drain();
	EXPECT_FALSE(oldCompleted);
}

// ============================================================================
// Lifetime Tests
// ============================================================================

/**
 * @brief Test that destroying the system drops the waiting jobs without running them, and outlives no handle
 * @details The handle survives the system: it only shares a stop state with the job, so cancelling it afterwards -
 *			which its destructor does - touches nothing that is gone
 */
TEST_F(JobSystemTest, Destructor_DropsWaitingJobs_WithoutRunningThem) {
	std::atomic<bool> worked = false;
	JobHandle handle;
	{
		JobSystem jobs{2, _queue};
		jobs.Pause();
		handle = jobs.Submit(JobPriority::Normal, [&] { worked = true; }, [] {});
	}

	EXPECT_FALSE(worked.load());
	EXPECT_EQ(_queue.GetCount(), 0u);
	EXPECT_TRUE(handle.IsValid());
	handle.Cancel();
}

/**
 * @brief Test that destroying the system waits for the job a worker is running, whose completion is still delivered
 */
TEST_F(JobSystemTest, Destructor_WaitsForTheRunningJob) {
	std::atomic<bool> started = false;
	std::atomic<bool> finished = false;
	bool completed = false;
	JobHandle handle;
	{
		JobSystem jobs{1, _queue};
		handle = jobs.Submit(JobPriority::Normal,
			[&] {
				started = true;
				std::this_thread::sleep_for(std::chrono::milliseconds(20));
				finished = true;
			},
			[&] { completed = true; });
		ASSERT_TRUE(WaitFor(started));
	}

	EXPECT_TRUE(finished.load());
	EXPECT_EQ(_queue.Drain(), 1u);
	EXPECT_TRUE(completed);
}

/**
 * @brief Test that several workers run every job of a larger batch, each exactly once, on more than one thread
 */
TEST_F(JobSystemTest, ManyWorkers_RunEveryJobOnce) {
	JobSystem jobs{4, _queue};

	constexpr int JobCount = 64;
	std::vector<int> calls(JobCount, 0);
	std::vector<JobHandle> handles;
	handles.reserve(JobCount);
	for (int index = 0; index < JobCount; ++index) {
		handles.push_back(jobs.Submit(JobPriority::Normal,
			[index] {
				std::this_thread::sleep_for(std::chrono::microseconds(200));
				return index;
			},
			[&calls](const int result) { ++calls[static_cast<std::size_t>(result)]; }));
	}

	ASSERT_TRUE(DrainUntil([&] { return jobs.GetPendingCount() == 0 and _queue.GetCount() == 0; }));

	for (int index = 0; index < JobCount; ++index)
		EXPECT_EQ(calls[static_cast<std::size_t>(index)], 1) << "job " << index;
}
