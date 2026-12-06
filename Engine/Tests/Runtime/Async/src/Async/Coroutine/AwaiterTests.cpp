//
// Module: CelestialEngine/Engine/Tests/Runtime/Async/Coroutine
// File: AwaiterTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

// Two halves. AwaiterTest gives the awaiter a fake operation, whose completion the test calls by hand: no thread, every
// step in order. JobSystemRunTest awaits real jobs: the work on a worker, the rest of the coroutine in a Drain

#include <CelestialEngine/Async/Coroutine/Awaiter.hpp>
#include <CelestialEngine/Async/Coroutine/Task.hpp>
#include <CelestialEngine/Async/Job/JobSystem.hpp>
#include <CelestialEngine/Async/MainThread/MainThreadQueue.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <functional>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using CE::Async::Awaiter;
using CE::Async::JobHandle;
using CE::Async::JobPriority;
using CE::Async::JobSystem;
using CE::Async::MainThreadQueue;
using CE::Async::Task;

namespace {

/// Long enough for a loaded CI machine, short enough that a hang fails the test instead of the job
constexpr auto Timeout = std::chrono::seconds(5);

/// A local of the coroutine that says when it is destroyed: the frame goes with it
struct Sentinel {
	bool& destroyed;
	/**
	 * @brief Records that the coroutine's frame is gone
	 */
	~Sentinel() { destroyed = true; }
};

/**
 * @brief An operation that only keeps its completion, for the test to call
 * @details What Start receives is what a real operation would call on the main thread; here the test calls it
 */
template <typename Result>
struct FakeOperation {
	using Completion = typename Awaiter<Result>::Completion;

	unsigned starts = 0;
	Completion completion;

	/**
	 * @brief An awaiter on this operation: awaiting it keeps the completion for the test and counts the start
	 * @return Awaiter<Result> The awaiter
	 */
	[[nodiscard]] Awaiter<Result> Await() {
		return Awaiter<Result>{[this](Completion received) {
			++starts;
			completion = std::move(received);
			return JobHandle{};
		}};
	}
};

// The coroutines take references to the test's own locals, which outlive them; real code takes its parameters by value

/**
 * @brief Awaits one int and stores it
 */
Task AwaitInt(FakeOperation<int>& operation, std::optional<int>& received) {
	received = co_await operation.Await();
}

/**
 * @brief Awaits a void operation and records that the body went on
 */
Task AwaitVoid(FakeOperation<void>& operation, bool& resumed) {
	co_await operation.Await();
	resumed = true;
}

/**
 * @brief Awaits an int and then a string, and records each step
 */
Task AwaitTwice(FakeOperation<int>& first, FakeOperation<std::string>& second, std::vector<std::string>& steps) {
	const int number = co_await first.Await();
	steps.push_back(std::to_string(number));
	const std::string text = co_await second.Await();
	steps.push_back(text);
}

}

#pragma region Awaiter

/**
 * @brief Test that the operation starts when the coroutine awaits it, not when the awaiter is made
 */
TEST(AwaiterTest, Start_RunsOnlyWhenAwaited) {
	FakeOperation<int> operation;
	{
		const auto unawaited = operation.Await();
		EXPECT_EQ(operation.starts, 0u);
	}

	std::optional<int> received;
	const Task task = AwaitInt(operation, received);

	EXPECT_EQ(operation.starts, 1u);
	EXPECT_FALSE(received.has_value());
}

/**
 * @brief Test that the completion's value becomes the value of the co_await, and the coroutine goes on
 */
TEST(AwaiterTest, Completion_ResumesWithTheResult) {
	FakeOperation<int> operation;
	std::optional<int> received;
	const Task task = AwaitInt(operation, received);

	operation.completion(42);

	ASSERT_TRUE(received.has_value());
	EXPECT_EQ(*received, 42);
	EXPECT_TRUE(task.IsDone());
}

/**
 * @brief Test that an operation with no result is awaited the same way: its completion takes no argument
 */
TEST(AwaiterTest, VoidOperation_ResumesWithNothing) {
	FakeOperation<void> operation;
	bool resumed = false;
	const Task task = AwaitVoid(operation, resumed);

	EXPECT_FALSE(resumed);
	operation.completion();

	EXPECT_TRUE(resumed);
	EXPECT_TRUE(task.IsDone());
}

/**
 * @brief Test that one coroutine awaits one operation after the other, each starting when the one before is done
 */
TEST(AwaiterTest, TwoAwaits_RunInOrder) {
	FakeOperation<int> first;
	FakeOperation<std::string> second;
	std::vector<std::string> steps;
	const Task task = AwaitTwice(first, second, steps);

	EXPECT_EQ(first.starts, 1u);
	EXPECT_EQ(second.starts, 0u);

	first.completion(7);
	EXPECT_EQ(steps, std::vector<std::string>{"7"});
	EXPECT_EQ(second.starts, 1u);

	second.completion("logo");
	EXPECT_EQ(steps, (std::vector<std::string>{"7", "logo"}));
	EXPECT_TRUE(task.IsDone());
}

#pragma endregion

#pragma region JobSystem::Run

namespace {

/**
 * @brief Test fixture for co_await JobSystem::Run
 * @details Owns the MainThreadQueue, declared before any system a test builds, so it outlives it as the application's
 *			does
 */
class JobSystemRunTest: public ::testing::Test {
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

protected:
	MainThreadQueue _queue;
};

/// What a coroutine saw: where its work ran, where its body went on, and what it got
struct Observed {
	std::thread::id workThread;
	std::thread::id bodyThread;
	std::optional<int> result;
	bool workRan = false;
	bool resumed = false;
	bool frameDestroyed = false;
};

/**
 * @brief Runs one job and records where the work and the body ran
 */
Task AwaitJob(JobSystem& jobs, Observed& observed) {
	const Sentinel sentinel{observed.frameDestroyed};

	// The work writes only what the test reads after the job is over; the body runs on the main thread
	observed.result = co_await jobs.Run(JobPriority::Normal, [&observed] {
		observed.workThread = std::this_thread::get_id();
		observed.workRan = true;
		return 6 * 7;
	});

	observed.bodyThread = std::this_thread::get_id();
	observed.resumed = true;
}

/**
 * @brief Runs a void job and records that the body went on
 */
Task AwaitVoidJob(JobSystem& jobs, std::atomic<bool>& workRan, bool& resumed) {
	co_await jobs.Run(JobPriority::Normal, [&workRan] { workRan = true; });
	resumed = true;
}

/**
 * @brief Runs two jobs, the second on the first one's result
 */
Task AwaitChain(JobSystem& jobs, std::vector<int>& results) {
	const int first = co_await jobs.Run(JobPriority::Normal, [] { return 1; });
	results.push_back(first);

	// The second job uses the first one's result, captured by value as any work must
	const int second = co_await jobs.Run(JobPriority::Normal, [first] { return first + 1; });
	results.push_back(second);
}

}

/**
 * @brief Test that the work runs on a worker and the coroutine goes on on the thread that drains, with the result
 */
TEST_F(JobSystemRunTest, Run_WorkOnAWorker_BodyOnTheDrainingThread) {
	JobSystem jobs{1, _queue};
	Observed observed;
	const Task task = AwaitJob(jobs, observed);

	ASSERT_TRUE(DrainUntil([&] { return observed.resumed; }));
	EXPECT_EQ(observed.result, 42);
	EXPECT_NE(observed.workThread, std::this_thread::get_id());
	EXPECT_EQ(observed.bodyThread, std::this_thread::get_id());
	EXPECT_TRUE(task.IsDone());
}

/**
 * @brief Test that a finished job does not resume the coroutine by itself: only a Drain does
 */
TEST_F(JobSystemRunTest, Run_NothingResumesBeforeTheDrain) {
	JobSystem jobs{1, _queue};
	Observed observed;
	const Task task = AwaitJob(jobs, observed);

	ASSERT_TRUE(WaitUntilRun(jobs));
	EXPECT_TRUE(observed.workRan);
	EXPECT_FALSE(observed.resumed);

	_queue.Drain();
	EXPECT_TRUE(observed.resumed);
}

/**
 * @brief Test that work returning nothing is awaited too
 */
TEST_F(JobSystemRunTest, Run_VoidWork) {
	JobSystem jobs{1, _queue};
	std::atomic<bool> workRan = false;
	bool resumed = false;
	const Task task = AwaitVoidJob(jobs, workRan, resumed);

	ASSERT_TRUE(DrainUntil([&] { return resumed; }));
	EXPECT_TRUE(workRan);
}

/**
 * @brief Test that one coroutine chains jobs, each one's result feeding the next
 */
TEST_F(JobSystemRunTest, Run_Chained) {
	JobSystem jobs{1, _queue};
	std::vector<int> results;
	const Task task = AwaitChain(jobs, results);

	ASSERT_TRUE(DrainUntil([&] { return task.IsDone(); }));
	EXPECT_EQ(results, (std::vector{1, 2}));
}

/**
 * @brief Test that cancelling the task before its job starts cancels the job: the work never runs
 * @details Paused, so the job is still waiting when the task's frame - and the awaiter's JobHandle in it - is destroyed
 */
TEST_F(JobSystemRunTest, Cancel_BeforeTheWork_SkipsTheWork) {
	JobSystem jobs{1, _queue};
	jobs.Pause();

	Observed observed;
	Task task = AwaitJob(jobs, observed);
	task.Cancel();
	EXPECT_TRUE(observed.frameDestroyed);

	jobs.Resume();
	ASSERT_TRUE(WaitUntilRun(jobs));
	_queue.Drain();

	EXPECT_FALSE(observed.workRan);
	EXPECT_FALSE(observed.resumed);
}

/**
 * @brief Test that cancelling the task after its work ran drops the resume: the frame is gone, nothing touches it
 */
TEST_F(JobSystemRunTest, Cancel_AfterTheWork_SkipsTheResume) {
	JobSystem jobs{1, _queue};
	Observed observed;
	Task task = AwaitJob(jobs, observed);

	ASSERT_TRUE(WaitUntilRun(jobs));
	EXPECT_TRUE(observed.workRan);
	EXPECT_EQ(_queue.GetCount(), 1u);

	task.Cancel();
	EXPECT_TRUE(observed.frameDestroyed);

	EXPECT_EQ(_queue.Drain(), 0u);
	EXPECT_FALSE(observed.resumed);
}

#pragma endregion
