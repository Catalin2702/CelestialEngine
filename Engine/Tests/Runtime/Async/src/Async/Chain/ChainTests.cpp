//
// Module: CelestialEngine/Engine/Tests/Runtime/Async/Chain
// File: ChainTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

// Chains on real job systems: the steps on the workers, the final value in a Drain. Most tests use two systems, as the
// engine does (the reader's and the job system), to check that a chain moves from one to the other on its own

#include <CelestialEngine/Async/Chain/Chain.hpp>
#include <CelestialEngine/Async/Coroutine/Task.hpp>
#include <CelestialEngine/Async/Job/JobSystem.hpp>
#include <CelestialEngine/Async/MainThread/MainThreadQueue.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>

using CE::Async::Chain;
using CE::Async::JobHandle;
using CE::Async::JobPriority;
using CE::Async::JobSystem;
using CE::Async::MainThreadQueue;
using CE::Async::Task;

namespace {

/// Long enough for a loaded CI machine, short enough that a hang fails the test instead of the job
constexpr auto Timeout = std::chrono::seconds(5);

enum class TestError {
	NotFound,
	Corrupt,
};

using IntResult = std::expected<int, TestError>;
using TextResult = std::expected<std::string, TestError>;

/**
 * @brief Test fixture for Chain
 * @details Owns the MainThreadQueue, declared before the two systems so it outlives them, as the application's does.
 *			"first" stands for the reader, "second" for the job system; one worker each, so each step's thread is known
 */
class ChainTest: public ::testing::Test {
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
	 * @brief Waits until the condition holds, without draining anything
	 * @return bool False when it did not hold within the timeout
	 */
	static bool WaitUntil(const std::function<bool()>& condition) {
		const auto deadline = std::chrono::steady_clock::now() + Timeout;
		while (not condition()) {
			if (std::chrono::steady_clock::now() > deadline)
				return false;
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		return true;
	}

	/**
	 * @brief Waits until neither system has a job
	 * @details A step queues the next one before it ends, so both at zero means the chain is done
	 */
	bool WaitUntilIdle() const {
		return WaitUntil([this] { return _first.GetPendingCount() == 0 and _second.GetPendingCount() == 0; });
	}

protected:
	MainThreadQueue _queue;
	JobSystem _first{1, _queue};
	JobSystem _second{1, _queue};
};

/// Where each step ran. Written by the workers, read by the test once the chain is over
struct Threads {
	std::thread::id first;
	std::thread::id second;
	std::thread::id completion;
};

}

#pragma region Building and starting

/**
 * @brief Test that building a chain starts nothing: Defer and Then only describe it
 */
TEST_F(ChainTest, Build_IsLazy) {
	std::atomic<bool> firstRan = false;
	std::atomic<bool> secondRan = false;
	{
		auto chain = _first.Defer(JobPriority::Normal, [&firstRan] { firstRan = true; return IntResult{1}; })
			.Then(_second, [&secondRan](const int value) { secondRan = true; return value + 1; });

		std::this_thread::sleep_for(std::chrono::milliseconds(20));
		EXPECT_EQ(_first.GetPendingCount(), 0u);
		EXPECT_EQ(_second.GetPendingCount(), 0u);
	}

	EXPECT_FALSE(firstRan);
	EXPECT_FALSE(secondRan);
	EXPECT_EQ(_queue.GetCount(), 0u);
}

/**
 * @brief Test that the steps run in order, each on its own system's worker, and the value reaches the draining thread
 */
TEST_F(ChainTest, Start_StepsOnTheWorkers_ValueOnTheDrainingThread) {
	Threads threads;
	std::optional<IntResult> received;

	const JobHandle handle = _first.Defer(JobPriority::Normal, [&threads] {
		threads.first = std::this_thread::get_id();
		return IntResult{20};
	})
	.Then(_second, [&threads](const int value) {
		threads.second = std::this_thread::get_id();
		return value * 2 + 2;
	})
	.Start([&](IntResult result) {
		threads.completion = std::this_thread::get_id();
		received = std::move(result);
	});

	EXPECT_TRUE(handle.IsValid());
	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));

	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(**received, 42);
	EXPECT_NE(threads.first, std::this_thread::get_id());
	EXPECT_NE(threads.second, std::this_thread::get_id());
	EXPECT_NE(threads.first, threads.second);
	EXPECT_EQ(threads.completion, std::this_thread::get_id());
}

/**
 * @brief Test that the whole chain posts once to the main thread: no Drain between its steps
 * @details Three steps, and nothing drained: if a step went through the main thread the chain would stop there
 */
TEST_F(ChainTest, Start_PostsOnlyTheFinalValue) {
	std::optional<IntResult> received;
	const JobHandle handle = _first.Defer(JobPriority::Normal, [] { return IntResult{1}; })
		.Then(_second, [](const int value) { return value + 1; })
		.Then(_first, [](const int value) { return value + 1; })
		.Start([&](IntResult result) { received = std::move(result); });

	ASSERT_TRUE(WaitUntil([this] { return _queue.GetCount() == 1; }));
	ASSERT_TRUE(WaitUntilIdle());
	EXPECT_EQ(_queue.GetCount(), 1u);
	EXPECT_FALSE(received.has_value());

	EXPECT_EQ(_queue.Drain(), 1u);
	ASSERT_TRUE(received.has_value());
	EXPECT_EQ(**received, 3);
}

/**
 * @brief Test that a step may change the value's type: what Then returns is the next step's value
 */
TEST_F(ChainTest, Then_Transform_ChangesTheValueType) {
	std::optional<TextResult> received;
	const JobHandle handle = _first.Defer(JobPriority::Normal, [] { return IntResult{7}; })
		.Then(_second, [](const int value) { return std::to_string(value); })
		.Start([&](TextResult result) { received = std::move(result); });

	static_assert(std::is_same_v<decltype(_first.Defer(JobPriority::Normal, [] { return IntResult{7}; })
		.Then(_second, [](int value) { return std::to_string(value); })), Chain<TextResult>>);

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(**received, "7");
}

#pragma endregion

#pragma region Errors

/**
 * @brief Test that an error skips every Then after it, and reaches the completion as it is
 */
TEST_F(ChainTest, Then_Error_SkipsTheSteps) {
	std::atomic<bool> stepRan = false;
	std::optional<IntResult> received;

	const JobHandle handle = _first.Defer(JobPriority::Normal, [] { return IntResult{std::unexpect, TestError::NotFound}; })
		.Then(_second, [&stepRan](const int value) { stepRan = true; return value; })
		.Then(_second, [&stepRan](const int value) { stepRan = true; return value; })
		.Start([&](IntResult result) { received = std::move(result); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_FALSE(received->has_value());
	EXPECT_EQ(received->error(), TestError::NotFound);
	EXPECT_FALSE(stepRan);
}

/**
 * @brief Test that a step returning an std::expected decides for the chain (and_then): its error skips the rest
 */
TEST_F(ChainTest, Then_AndThen_AStepCanFail) {
	std::atomic<bool> laterRan = false;
	std::optional<IntResult> received;

	const JobHandle handle = _first.Defer(JobPriority::Normal, [] { return IntResult{1}; })
		.Then(_second, [](int) { return IntResult{std::unexpect, TestError::Corrupt}; })
		.Then(_second, [&laterRan](const int value) { laterRan = true; return value; })
		.Start([&](IntResult result) { received = std::move(result); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_FALSE(received->has_value());
	EXPECT_EQ(received->error(), TestError::Corrupt);
	EXPECT_FALSE(laterRan);
}

/**
 * @brief Test that Catch turns an error into a value, and the steps after it run with that value
 */
TEST_F(ChainTest, Catch_Recovers_AndTheChainGoesOn) {
	std::optional<TextResult> received;
	std::optional<TestError> caught;

	const JobHandle handle = _first.Defer(JobPriority::Normal, [] { return IntResult{std::unexpect, TestError::NotFound}; })
		.Catch(_second, [&caught](const TestError error) { caught = error; return IntResult{-1}; })
		.Then(_second, [](const int value) { return std::to_string(value); })
		.Start([&](TextResult result) { received = std::move(result); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_TRUE(received->has_value());
	EXPECT_EQ(**received, "-1");
	EXPECT_EQ(caught, TestError::NotFound);
}

/**
 * @brief Test that Catch is skipped when the chain carries a value
 */
TEST_F(ChainTest, Catch_Value_SkipsTheHandler) {
	std::atomic<bool> handlerRan = false;
	std::optional<IntResult> received;

	const JobHandle handle = _first.Defer(JobPriority::Normal, [] { return IntResult{5}; })
		.Catch(_second, [&handlerRan](TestError) { handlerRan = true; return IntResult{0}; })
		.Start([&](IntResult result) { received = std::move(result); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	EXPECT_EQ(**received, 5);
	EXPECT_FALSE(handlerRan);
}

#pragma endregion

#pragma region Cancellation

/**
 * @brief Test that cancelling before the first step starts skips the whole chain
 * @details Paused, so the first step is still waiting when the handle cancels it
 */
TEST_F(ChainTest, Cancel_BeforeTheFirstStep_NothingRuns) {
	_first.Pause();

	std::atomic<bool> firstRan = false;
	std::atomic<bool> secondRan = false;
	bool completed = false;

	JobHandle handle = _first.Defer(JobPriority::Normal, [&firstRan] { firstRan = true; return IntResult{1}; })
		.Then(_second, [&secondRan](const int value) { secondRan = true; return value; })
		.Start([&](IntResult) { completed = true; });

	handle.Cancel();
	_first.Resume();

	ASSERT_TRUE(WaitUntilIdle());
	_queue.Drain();

	EXPECT_FALSE(firstRan);
	EXPECT_FALSE(secondRan);
	EXPECT_FALSE(completed);
}

/**
 * @brief Test that cancelling while a step runs keeps the next one from ever being queued
 * @details The first step waits on a gate the test opens only after cancelling: when it ends, the chain is already
 *			cancelled, so the second system never sees a job
 */
TEST_F(ChainTest, Cancel_DuringAStep_TheNextIsNeverQueued) {
	std::atomic<bool> started = false;
	std::atomic<bool> gate = false;
	std::atomic<bool> secondRan = false;
	bool completed = false;
	_second.Pause(); // A queued step would stay here, visible in the count

	JobHandle handle = _first.Defer(JobPriority::Normal, [&started, &gate] {
		started = true;
		while (not gate)
			std::this_thread::yield();
		return IntResult{1};
	})
	.Then(_second, [&secondRan](const int value) { secondRan = true; return value; })
	.Start([&](IntResult) { completed = true; });

	ASSERT_TRUE(WaitUntil([&] { return started.load(); }));

	handle.Cancel();
	gate = true;

	ASSERT_TRUE(WaitUntil([this] { return _first.GetPendingCount() == 0; }));
	EXPECT_EQ(_second.GetPendingCount(), 0u);

	_second.Resume();
	_queue.Drain();
	EXPECT_FALSE(secondRan);
	EXPECT_FALSE(completed);
}

/**
 * @brief Test that cancelling once the steps are done drops the final value: the completion never runs
 */
TEST_F(ChainTest, Cancel_AfterTheSteps_SkipsTheCompletion) {
	bool completed = false;
	JobHandle handle = _first.Defer(JobPriority::Normal, [] { return IntResult{1}; })
		.Then(_second, [](const int value) { return value; })
		.Start([&](IntResult) { completed = true; });

	ASSERT_TRUE(WaitUntil([this] { return _queue.GetCount() == 1; }));
	handle.Cancel();

	EXPECT_EQ(_queue.Drain(), 0u);
	EXPECT_FALSE(completed);
}

/**
 * @brief Test that the handle cancels the chain when it is destroyed, as a job's does
 */
TEST_F(ChainTest, HandleDestroyed_CancelsTheChain) {
	_first.Pause();

	std::atomic<bool> firstRan = false;
	bool completed = false;
	{
		const JobHandle handle = _first.Defer(JobPriority::Normal, [&firstRan] { firstRan = true; return IntResult{1}; })
			.Start([&](IntResult) { completed = true; });
	}

	_first.Resume();
	ASSERT_TRUE(WaitUntilIdle());
	_queue.Drain();

	EXPECT_FALSE(firstRan);
	EXPECT_FALSE(completed);
}

#pragma endregion

#pragma region co_await

namespace {

// The coroutines take references to the test's own locals, which outlive them; real code takes its parameters by value

/**
 * @brief Awaits a chain of three steps over the two systems, and records the value and the thread it resumed on
 */
Task AwaitChain(JobSystem& first, JobSystem& second, std::optional<IntResult>& received, std::thread::id& bodyThread) {
	received = co_await first.Defer(JobPriority::Normal, [] { return IntResult{20}; })
		.Then(second, [](const int value) { return value + 1; })
		.Then(first, [](const int value) { return value * 2; });

	bodyThread = std::this_thread::get_id();
}

}

/**
 * @brief Test that co_await on a chain gives its final value, and resumes the body in a single Drain
 */
TEST_F(ChainTest, CoAwait_ResumesOnceWithTheFinalValue) {
	std::optional<IntResult> received;
	std::thread::id bodyThread;
	const Task task = AwaitChain(_first, _second, received, bodyThread);

	ASSERT_TRUE(WaitUntil([this] { return _queue.GetCount() == 1; }));
	EXPECT_FALSE(received.has_value());

	EXPECT_EQ(_queue.Drain(), 1u);
	ASSERT_TRUE(received.has_value());
	EXPECT_EQ(**received, 42);
	EXPECT_EQ(bodyThread, std::this_thread::get_id());
	EXPECT_TRUE(task.IsDone());
}

/**
 * @brief Test that destroying the task that awaits a chain cancels the chain: no step runs, the body never resumes
 */
TEST_F(ChainTest, CoAwait_CancelledTask_CancelsTheChain) {
	_first.Pause();

	std::optional<IntResult> received;
	std::thread::id bodyThread;
	Task task = AwaitChain(_first, _second, received, bodyThread);
	EXPECT_EQ(_first.GetPendingCount(), 1u);

	task.Cancel();
	_first.Resume();

	ASSERT_TRUE(WaitUntilIdle());
	EXPECT_EQ(_queue.Drain(), 0u);
	EXPECT_FALSE(received.has_value());
}

#pragma endregion
