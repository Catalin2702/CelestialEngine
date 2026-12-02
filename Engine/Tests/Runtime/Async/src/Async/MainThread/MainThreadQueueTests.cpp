//
// Module: CelestialEngine/Engine/Tests/Runtime/Async/MainThread
// File: MainThreadQueueTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include <CelestialEngine/Async/MainThread/MainThreadQueue.hpp>

#include <gtest/gtest.h>

#include <optional>
#include <stop_token>
#include <thread>
#include <vector>

using CE::Async::MainThreadQueue;

/**
 * @brief Test that a posted task waits for Drain, and Drain runs it once
 */
TEST(MainThreadQueueTest, Drain_RunsWhatWasPosted_Once) {
	MainThreadQueue queue;

	int calls = 0;
	queue.Post([&] { ++calls; });

	EXPECT_EQ(calls, 0);
	EXPECT_EQ(queue.GetCount(), 1u);

	EXPECT_EQ(queue.Drain(), 1u);
	EXPECT_EQ(queue.Drain(), 0u);
	EXPECT_EQ(calls, 1);
	EXPECT_EQ(queue.GetCount(), 0u);
}

/**
 * @brief Test that the tasks run in the order they were posted
 */
TEST(MainThreadQueueTest, Drain_KeepsThePostingOrder) {
	MainThreadQueue queue;

	std::vector<int> order;
	for (int index = 0; index < 5; ++index)
		queue.Post([&order, index] { order.push_back(index); });

	queue.Drain();
	EXPECT_EQ(order, (std::vector<int>{0, 1, 2, 3, 4}));
}

/**
 * @brief Test that a task posted from another thread runs on the thread that drains, not on the one that posted
 */
TEST(MainThreadQueueTest, Post_FromAnotherThread_RunsOnTheDrainingThread) {
	MainThreadQueue queue;

	std::optional<std::thread::id> ranOn;
	std::thread poster([&] { queue.Post([&] { ranOn = std::this_thread::get_id(); }); });
	poster.join();

	EXPECT_FALSE(ranOn.has_value());
	queue.Drain();
	ASSERT_TRUE(ranOn.has_value());
	EXPECT_EQ(*ranOn, std::this_thread::get_id());
}

/**
 * @brief Test that a task whose token was stopped is skipped and not counted
 */
TEST(MainThreadQueueTest, Drain_SkipsAStoppedTask) {
	MainThreadQueue queue;

	std::stop_source source;
	bool called = false;
	queue.Post([&] { called = true; }, source.get_token());
	source.request_stop();

	EXPECT_EQ(queue.Drain(), 0u);
	EXPECT_FALSE(called);
}

/**
 * @brief Test that a task may stop a later task of the same Drain: the token is checked right before each call
 */
TEST(MainThreadQueueTest, Drain_ATaskCanStopALaterOne) {
	MainThreadQueue queue;

	std::stop_source second;
	bool secondCalled = false;
	queue.Post([&] { second.request_stop(); });
	queue.Post([&] { secondCalled = true; }, second.get_token());

	EXPECT_EQ(queue.Drain(), 1u);
	EXPECT_FALSE(secondCalled);
}

/**
 * @brief Test that a task may post another one without deadlocking, and that it runs at the next Drain, not this one
 * @details Drain runs the tasks without its lock; and it only runs what was there when it started, so a task that
 *			keeps posting itself cannot hold the frame forever.
 */
TEST(MainThreadQueueTest, Post_FromATask_RunsAtTheNextDrain) {
	MainThreadQueue queue;

	bool innerCalled = false;
	queue.Post([&] { queue.Post([&] { innerCalled = true; }); });

	EXPECT_EQ(queue.Drain(), 1u);
	EXPECT_FALSE(innerCalled);

	EXPECT_EQ(queue.Drain(), 1u);
	EXPECT_TRUE(innerCalled);
}

/**
 * @brief Test that destroying the queue drops what it holds without calling it
 */
TEST(MainThreadQueueTest, Destructor_DropsTheTasks_WithoutCallingThem) {
	bool called = false;
	{
		MainThreadQueue queue;
		queue.Post([&] { called = true; });
	}
	EXPECT_FALSE(called);
}
