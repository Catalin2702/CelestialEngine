//
// Module: CelestialEngine/Engine/Tests/Runtime/Async/Coroutine
// File: TaskScopeTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

// TaskScopeTest drives the tasks by hand, through a Gate, so the order in which they finish is the test's own.
// TaskScopeJobTest spawns a task awaiting a real job, to check that cancelling the scope cancels the job.
//
// Whether a frame still exists is read from a std::shared_ptr parameter: parameters live in the frame until it is
// destroyed (unlike the body's locals, gone at its end), so the token's use count drops back to 1 only then

#include <CelestialEngine/Async/Coroutine/Task.hpp>
#include <CelestialEngine/Async/Coroutine/TaskScope.hpp>
#include <CelestialEngine/Async/Job/JobSystem.hpp>
#include <CelestialEngine/Async/MainThread/MainThreadQueue.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <coroutine>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

using CE::Async::JobPriority;
using CE::Async::JobSystem;
using CE::Async::MainThreadQueue;
using CE::Async::Task;
using CE::Async::TaskScope;

namespace {

/// Long enough for a loaded CI machine, short enough that a hang fails the test instead of the job
constexpr auto Timeout = std::chrono::seconds(5);

/// Where a coroutine waits until the test lets it go on
struct Gate {
	std::coroutine_handle<> waiting;

	/**
	 * @brief Resumes the coroutine waiting here, once
	 */
	void Open() {
		ASSERT_TRUE(waiting) << "Nothing is waiting at the gate";
		std::exchange(waiting, {}).resume();
	}
};

/// co_await Wait(gate): suspends and leaves the coroutine's handle at the gate
struct Wait {
	Gate& gate;

	/**
	 * @brief Never ready: always suspends
	 */
	[[nodiscard]] bool await_ready() const noexcept { return false; }
	/**
	 * @brief Leaves the coroutine at the gate
	 * @param coroutine The coroutine that waits
	 */
	void await_suspend(const std::coroutine_handle<> coroutine) const noexcept { gate.waiting = coroutine; }
	/**
	 * @brief Nothing to give back
	 */
	void await_resume() const noexcept {}
};

/// One more owner of the token while the frame exists
using FrameToken = std::shared_ptr<int>;

// The coroutines take references to the test's own locals, which outlive them; real code takes its parameters by value

/**
 * @brief Waits at the gate, then records its id
 */
Task WaitThenRecord([[maybe_unused]] FrameToken token, Gate& gate, std::vector<int>& steps, const int id) {
	co_await Wait{gate};
	steps.push_back(id);
}

/**
 * @brief Finishes without awaiting anything
 */
Task NoAwait([[maybe_unused]] FrameToken token) {
	co_return;
}

/**
 * @brief Waits, then spawns a child into the scope it belongs to and finishes before the child does
 */
Task SpawnAChild(TaskScope& scope, Gate& gate, Gate& childGate, std::vector<int>& steps) {
	co_await Wait{gate};
	scope.Spawn(WaitThenRecord(std::make_shared<int>(), childGate, steps, 2));
	steps.push_back(1);
}

/**
 * @brief Runs one job and records that the body went on
 */
Task AwaitJob(JobSystem& jobs, [[maybe_unused]] FrameToken token, std::atomic<bool>& workRan, bool& resumed) {
	co_await jobs.Run(JobPriority::Normal, [&workRan] { workRan = true; });
	resumed = true;
}

}

/**
 * @brief Test that a new scope owns nothing
 */
TEST(TaskScopeTest, DefaultConstructed_IsEmpty) {
	const TaskScope scope;
	EXPECT_TRUE(scope.IsEmpty());
	EXPECT_EQ(scope.GetCount(), 0u);
}

/**
 * @brief Test that a spawned task waiting at its first co_await is kept, frame and all
 */
TEST(TaskScopeTest, Spawn_KeepsARunningTask) {
	const auto token = std::make_shared<int>();
	Gate gate;
	std::vector<int> steps;

	TaskScope scope;
	scope.Spawn(WaitThenRecord(token, gate, steps, 1));

	EXPECT_EQ(scope.GetCount(), 1u);
	EXPECT_EQ(token.use_count(), 2);
	EXPECT_TRUE(steps.empty());
}

/**
 * @brief Test that a task finishing leaves the scope at once, and its frame is freed right then: no polling
 */
TEST(TaskScopeTest, FinishedTask_LeavesAndFreesItsFrameAtOnce) {
	const auto token = std::make_shared<int>();
	Gate gate;
	std::vector<int> steps;

	TaskScope scope;
	scope.Spawn(WaitThenRecord(token, gate, steps, 1));
	gate.Open();

	EXPECT_EQ(steps, std::vector<int>{1});
	EXPECT_TRUE(scope.IsEmpty());
	EXPECT_EQ(token.use_count(), 1);
}

/**
 * @brief Test that a task already finished when spawned (it never awaited) is freed instead of kept
 */
TEST(TaskScopeTest, Spawn_FinishedTask_IsFreedAtOnce) {
	const auto token = std::make_shared<int>();

	TaskScope scope;
	scope.Spawn(NoAwait(token));

	EXPECT_TRUE(scope.IsEmpty());
	EXPECT_EQ(token.use_count(), 1);
}

/**
 * @brief Test that tasks finishing out of order leave the others in place
 * @details Finishing the first moves the last into its slot: the moved task must still know where it is, or its own
 *			end would remove the wrong one
 */
TEST(TaskScopeTest, FinishingOutOfOrder_KeepsTheOthers) {
	const auto token = std::make_shared<int>();
	Gate a, b, c;
	std::vector<int> steps;

	TaskScope scope;
	scope.Spawn(WaitThenRecord(token, a, steps, 1));
	scope.Spawn(WaitThenRecord(token, b, steps, 2));
	scope.Spawn(WaitThenRecord(token, c, steps, 3));
	ASSERT_EQ(token.use_count(), 4);

	a.Open(); // C moves into A's slot
	EXPECT_EQ(scope.GetCount(), 2u);
	EXPECT_EQ(token.use_count(), 3);

	c.Open(); // from its new slot
	EXPECT_EQ(scope.GetCount(), 1u);
	EXPECT_EQ(token.use_count(), 2);

	b.Open();
	EXPECT_TRUE(scope.IsEmpty());
	EXPECT_EQ(token.use_count(), 1);
	EXPECT_EQ(steps, (std::vector<int>{1, 3, 2}));
}

/**
 * @brief Test that CancelAll destroys every waiting task without running the rest of its body
 */
TEST(TaskScopeTest, CancelAll_DestroysEveryTask) {
	const auto token = std::make_shared<int>();
	Gate a, b;
	std::vector<int> steps;

	TaskScope scope;
	scope.Spawn(WaitThenRecord(token, a, steps, 1));
	scope.Spawn(WaitThenRecord(token, b, steps, 2));
	scope.CancelAll();

	EXPECT_TRUE(scope.IsEmpty());
	EXPECT_EQ(token.use_count(), 1);
	EXPECT_TRUE(steps.empty());
}

/**
 * @brief Test that the scope going away cancels what it still owns
 */
TEST(TaskScopeTest, Destructor_CancelsTheTasks) {
	const auto token = std::make_shared<int>();
	Gate gate;
	std::vector<int> steps;

	{
		TaskScope scope;
		scope.Spawn(WaitThenRecord(token, gate, steps, 1));
		ASSERT_EQ(token.use_count(), 2);
	}

	EXPECT_EQ(token.use_count(), 1);
	EXPECT_TRUE(steps.empty());
}

/**
 * @brief Test that a task may spawn into its own scope and finish first: the child stays, then leaves on its own
 */
TEST(TaskScopeTest, Spawn_FromATaskOfTheScope) {
	Gate parentGate, childGate;
	std::vector<int> steps;

	TaskScope scope;
	scope.Spawn(SpawnAChild(scope, parentGate, childGate, steps));
	ASSERT_EQ(scope.GetCount(), 1u);

	parentGate.Open();
	EXPECT_EQ(scope.GetCount(), 1u); // The parent left, the child is waiting
	EXPECT_EQ(steps, std::vector<int>{1});

	childGate.Open();
	EXPECT_TRUE(scope.IsEmpty());
	EXPECT_EQ(steps, (std::vector<int>{1, 2}));
}

namespace {

/**
 * @brief Test fixture for a scope whose task awaits a real job
 * @details Owns the MainThreadQueue, declared before any system a test builds, so it outlives it as the application's
 *			does
 */
class TaskScopeJobTest: public ::testing::Test {
protected:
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

}

/**
 * @brief Test that a task in the scope finishes through a Drain and leaves it
 */
TEST_F(TaskScopeJobTest, Drain_FinishesTheTask_AndItLeaves) {
	JobSystem jobs{1, _queue};
	const auto token = std::make_shared<int>();
	std::atomic<bool> workRan = false;
	bool resumed = false;

	TaskScope scope;
	scope.Spawn(AwaitJob(jobs, token, workRan, resumed));

	ASSERT_TRUE(WaitUntilRun(jobs));
	EXPECT_EQ(_queue.Drain(), 1u);

	EXPECT_TRUE(resumed);
	EXPECT_TRUE(scope.IsEmpty());
	EXPECT_EQ(token.use_count(), 1);
}

/**
 * @brief Test that CancelAll on a task waiting for a finished job skips its resume: the job is cancelled with the frame
 */
TEST_F(TaskScopeJobTest, CancelAll_CancelsTheAwaitedJob) {
	JobSystem jobs{1, _queue};
	const auto token = std::make_shared<int>();
	std::atomic<bool> workRan = false;
	bool resumed = false;

	TaskScope scope;
	scope.Spawn(AwaitJob(jobs, token, workRan, resumed));

	ASSERT_TRUE(WaitUntilRun(jobs));
	EXPECT_TRUE(workRan);
	scope.CancelAll();

	EXPECT_EQ(_queue.Drain(), 0u);
	EXPECT_FALSE(resumed);
	EXPECT_EQ(token.use_count(), 1);
}
