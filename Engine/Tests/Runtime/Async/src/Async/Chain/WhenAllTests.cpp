//
// Module: CelestialEngine/Engine/Tests/Runtime/Async/Chain
// File: WhenAllTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-06
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#include <CelestialEngine/Async/Chain/Chain.hpp>
#include <CelestialEngine/Async/Chain/WhenAll.hpp>
#include <CelestialEngine/Async/Coroutine/Task.hpp>
#include <CelestialEngine/Async/Job/JobSystem.hpp>
#include <CelestialEngine/Async/MainThread/MainThreadQueue.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <expected>
#include <functional>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

using CE::Async::Chain;
using CE::Async::JobHandle;
using CE::Async::JobPriority;
using CE::Async::JobSystem;
using CE::Async::MainThreadQueue;
using CE::Async::Task;
using CE::Async::WhenAll;

namespace {

/// Long enough for a loaded CI machine, short enough that a hang fails the test instead of the job
constexpr auto Timeout = std::chrono::seconds(5);

enum class TestError {
	NotFound,
};

using IntResult = std::expected<int, TestError>;
using IntResults = std::vector<IntResult>;

/**
 * @brief Test fixture for WhenAll
 * @details Three workers, so the chains really run side by side and can finish in any order
 */
class WhenAllTest: public ::testing::Test {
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
	 * @brief A chain of two steps whose first one sleeps: the larger the delay, the later it finishes
	 * @param value What the first step returns; the second multiplies it by ten
	 * @param milliseconds How long the first step sleeps
	 */
	Chain<IntResult> Delayed(const int value, const int milliseconds) {
		return _jobs.Defer(JobPriority::Normal, [value, milliseconds] {
			std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
			return IntResult{value};
		})
		.Then(_jobs, [](const int result) { return result * 10; });
	}

protected:
	MainThreadQueue _queue;
	JobSystem _jobs{3, _queue};
};

}

/**
 * @brief Test that the results come in the order the chains were given, not in the order they finished
 */
TEST_F(WhenAllTest, Results_InTheGivenOrder) {
	std::vector<Chain<IntResult>> chains;
	chains.push_back(Delayed(1, 30));
	chains.push_back(Delayed(2, 15));
	chains.push_back(Delayed(3, 0));

	std::optional<IntResults> received;
	const JobHandle handle = WhenAll(std::move(chains)).Start([&](IntResults results) { received = std::move(results); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_EQ(received->size(), 3u);
	EXPECT_EQ((*received)[0], IntResult{10});
	EXPECT_EQ((*received)[1], IntResult{20});
	EXPECT_EQ((*received)[2], IntResult{30});
}

/**
 * @brief Test that WhenAll is lazy too: the chains start with it, not when they are listed
 */
TEST_F(WhenAllTest, Build_IsLazy) {
	std::atomic<int> ran = 0;
	{
		std::vector<Chain<IntResult>> chains;
		for (int index = 0; index < 3; ++index)
			chains.push_back(_jobs.Defer(JobPriority::Normal, [&ran, index] { ++ran; return IntResult{index}; }));

		auto all = WhenAll(std::move(chains));
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
		EXPECT_EQ(_jobs.GetPendingCount(), 0u);
	}
	EXPECT_EQ(ran, 0);
}

/**
 * @brief Test that one chain failing does not stop the others: each result says for itself whether it failed
 */
TEST_F(WhenAllTest, OneError_TheOthersStillDeliver) {
	std::vector<Chain<IntResult>> chains;
	chains.push_back(Delayed(1, 0));
	chains.push_back(_jobs.Defer(JobPriority::Normal, [] { return IntResult{std::unexpect, TestError::NotFound}; }));
	chains.push_back(Delayed(3, 0));

	std::optional<IntResults> received;
	const JobHandle handle = WhenAll(std::move(chains)).Start([&](IntResults results) { received = std::move(results); });

	ASSERT_TRUE(DrainUntil([&] { return received.has_value(); }));
	ASSERT_EQ(received->size(), 3u);
	EXPECT_EQ((*received)[0], IntResult{10});
	ASSERT_FALSE((*received)[1].has_value());
	EXPECT_EQ((*received)[1].error(), TestError::NotFound);
	EXPECT_EQ((*received)[2], IntResult{30});
}

/**
 * @brief Test that the whole group reaches the main thread once: one post, one Drain
 */
TEST_F(WhenAllTest, Delivery_OnePostForTheGroup) {
	std::vector<Chain<IntResult>> chains;
	for (int index = 0; index < 4; ++index)
		chains.push_back(Delayed(index, 0));

	std::optional<IntResults> received;
	const JobHandle handle = WhenAll(std::move(chains)).Start([&](IntResults results) { received = std::move(results); });

	ASSERT_TRUE(WaitUntil([this] { return _queue.GetCount() == 1; }));
	ASSERT_TRUE(WaitUntil([this] { return _jobs.GetPendingCount() == 0; }));
	EXPECT_EQ(_queue.GetCount(), 1u);

	EXPECT_EQ(_queue.Drain(), 1u);
	ASSERT_TRUE(received.has_value());
	EXPECT_EQ(received->size(), 4u);
}

/**
 * @brief Test that cancelling the group cancels every chain in it: one stop token for all of them
 */
TEST_F(WhenAllTest, Cancel_SkipsEveryChain) {
	_jobs.Pause();

	std::atomic<int> ran = 0;
	std::vector<Chain<IntResult>> chains;
	for (int index = 0; index < 3; ++index)
		chains.push_back(_jobs.Defer(JobPriority::Normal, [&ran, index] { ++ran; return IntResult{index}; }));

	bool completed = false;
	JobHandle handle = WhenAll(std::move(chains)).Start([&](IntResults) { completed = true; });
	EXPECT_EQ(_jobs.GetPendingCount(), 3u);

	handle.Cancel();
	_jobs.Resume();

	ASSERT_TRUE(WaitUntil([this] { return _jobs.GetPendingCount() == 0; }));
	_queue.Drain();
	EXPECT_EQ(ran, 0);
	EXPECT_FALSE(completed);
}

namespace {

/**
 * @brief Awaits every given chain at once and stores their results
 */
Task AwaitAll(std::vector<Chain<IntResult>> chains, std::optional<IntResults>& received) {
	received = co_await WhenAll(std::move(chains));
}

}

/**
 * @brief Test that a coroutine awaits the whole group at once
 */
TEST_F(WhenAllTest, CoAwait_GivesEveryResult) {
	std::vector<Chain<IntResult>> chains;
	chains.push_back(Delayed(4, 10));
	chains.push_back(Delayed(2, 0));

	std::optional<IntResults> received;
	const Task task = AwaitAll(std::move(chains), received);

	ASSERT_TRUE(DrainUntil([&] { return task.IsDone(); }));
	ASSERT_TRUE(received.has_value());
	EXPECT_EQ(*received, (IntResults{IntResult{40}, IntResult{20}}));
}
