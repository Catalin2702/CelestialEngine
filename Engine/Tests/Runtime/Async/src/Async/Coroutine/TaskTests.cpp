//
// Module: CelestialEngine/Engine/Tests/Runtime/Async/Coroutine
// File: TaskTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

// The Task alone, with no job system: a hand-made awaiter (Gate) suspends the coroutine and the test resumes it, so
// every step is on the test's thread and in the test's order

#include <CelestialEngine/Async/Coroutine/Task.hpp>

#include <gtest/gtest.h>

#include <coroutine>
#include <string>
#include <utility>
#include <vector>

using CE::Async::Task;

namespace {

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

/// A local of the coroutine that says when it is destroyed: the frame goes with it
struct Sentinel {
	bool& destroyed;
	/**
	 * @brief Records that the coroutine's frame is gone
	 */
	~Sentinel() { destroyed = true; }
};

// The coroutines take references to the test's own locals, which outlive them; real code takes its parameters by value

/**
 * @brief Records a step before and after waiting at the gate
 */
Task RecordAroundAWait(std::vector<int>& steps, Gate& gate, bool& frameDestroyed) {
	const Sentinel sentinel{frameDestroyed};
	steps.push_back(1);
	co_await Wait{gate};
	steps.push_back(2);
}

/**
 * @brief Records one step and finishes without awaiting anything
 */
Task NoAwait(std::vector<int>& steps) {
	steps.push_back(1);
	co_return;
}

/**
 * @brief Waits at the gate, then copies its value parameter out
 */
Task KeepAString(std::string text, Gate& gate, std::string& seen) {
	co_await Wait{gate};
	seen = text;
}

}

/**
 * @brief Test that a default task stands for nothing, and cancelling it does nothing
 */
TEST(TaskTest, DefaultConstructed_IsEmpty) {
	Task task;
	EXPECT_FALSE(task.IsValid());
	EXPECT_FALSE(task.IsDone());

	task.Cancel();
	EXPECT_FALSE(task.IsValid());
}

/**
 * @brief Test that calling a coroutine runs its body at once, up to the first co_await
 */
TEST(TaskTest, Call_RunsTheBodyUpToTheFirstAwait) {
	std::vector<int> steps;
	Gate gate;
	bool destroyed = false;

	const Task task = RecordAroundAWait(steps, gate, destroyed);

	EXPECT_EQ(steps, std::vector{1});
	EXPECT_TRUE(task.IsValid());
	EXPECT_FALSE(task.IsDone());
	EXPECT_TRUE(gate.waiting);
}

/**
 * @brief Test that the coroutine goes on from where it stopped, and stays the task's once it is done
 * @details The body's locals end with the body, as in any function; the frame itself waits at final_suspend, for the
 *			task to free it
 */
TEST(TaskTest, Resume_RunsTheRest_AndTheTaskKeepsTheFrame) {
	std::vector<int> steps;
	Gate gate;
	bool destroyed = false;

	const Task task = RecordAroundAWait(steps, gate, destroyed);
	gate.Open();

	EXPECT_EQ(steps, (std::vector{1, 2}));
	EXPECT_TRUE(task.IsDone());
	EXPECT_TRUE(task.IsValid());
	EXPECT_TRUE(destroyed);
}

/**
 * @brief Test that a coroutine with nothing to wait for is done when the call returns
 */
TEST(TaskTest, NoAwait_IsDoneWhenTheCallReturns) {
	std::vector<int> steps;
	const Task task = NoAwait(steps);

	EXPECT_EQ(steps, std::vector{1});
	EXPECT_TRUE(task.IsDone());
}

/**
 * @brief Test that Cancel destroys a waiting coroutine: its locals go, and the rest of the body never runs
 */
TEST(TaskTest, Cancel_DestroysAWaitingCoroutine) {
	std::vector<int> steps;
	Gate gate;
	bool destroyed = false;

	Task task = RecordAroundAWait(steps, gate, destroyed);
	task.Cancel();

	EXPECT_TRUE(destroyed);
	EXPECT_FALSE(task.IsValid());
	EXPECT_EQ(steps, std::vector{1});
}

/**
 * @brief Test that the destructor destroys the frame, as Cancel does
 */
TEST(TaskTest, Destructor_DestroysTheFrame) {
	std::vector<int> steps;
	Gate gate;
	bool destroyed = false;

	{
		const Task task = RecordAroundAWait(steps, gate, destroyed);
		EXPECT_FALSE(destroyed);
	}

	EXPECT_TRUE(destroyed);
}

/**
 * @brief Test that moving hands the coroutine over: the moved-from task is empty and destroys nothing
 */
TEST(TaskTest, Move_TransfersTheCoroutine) {
	std::vector<int> steps;
	Gate gate;
	bool destroyed = false;

	Task from = RecordAroundAWait(steps, gate, destroyed);
	Task to = std::move(from);

	EXPECT_FALSE(from.IsValid());
	EXPECT_TRUE(to.IsValid());

	from.Cancel();
	EXPECT_FALSE(destroyed);

	to.Cancel();
	EXPECT_TRUE(destroyed);
}

/**
 * @brief Test that assigning a task over another cancels the old coroutine first, as JobHandle does
 */
TEST(TaskTest, MoveAssign_CancelsTheOldCoroutine) {
	std::vector<int> steps;
	Gate firstGate;
	Gate secondGate;
	bool firstDestroyed = false;
	bool secondDestroyed = false;

	Task task = RecordAroundAWait(steps, firstGate, firstDestroyed);
	task = RecordAroundAWait(steps, secondGate, secondDestroyed);

	EXPECT_TRUE(firstDestroyed);
	EXPECT_FALSE(secondDestroyed);
	EXPECT_TRUE(task.IsValid());
}

/**
 * @brief Test that a parameter taken by value lives in the frame: the caller's string may be gone when the body resumes
 */
TEST(TaskTest, ValueParameters_AreCopiedIntoTheFrame) {
	Gate gate;
	std::string seen;

	Task task;
	{
		std::string text = "logo";
		task = KeepAString(text, gate, seen);
		text.assign(text.size(), 'x');
	}
	gate.Open();

	EXPECT_EQ(seen, "logo");
}
