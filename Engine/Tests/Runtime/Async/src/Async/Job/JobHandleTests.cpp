//
// Module: CelestialEngine/Engine/Tests/Runtime/Async/Job
// File: JobHandleTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include <CelestialEngine/Async/Job/JobHandle.hpp>
#include <CelestialEngine/Async/Job/JobPriority.hpp>

#include <gtest/gtest.h>

#include <format>

using CE::Async::JobHandle;
using CE::Async::JobPriority;

/**
 * @brief Test that an empty handle stands for nothing, and that cancelling it is harmless
 */
TEST(JobHandleTest, Default_IsEmpty) {
	JobHandle handle;

	EXPECT_FALSE(handle.IsValid());
	handle.Cancel();
	EXPECT_FALSE(handle.IsValid());
}

/**
 * @brief Test that the priorities have names, for logs
 */
TEST(JobPriorityTest, Format_NamesEveryPriority) {
	EXPECT_EQ(std::format("{}", JobPriority::Low), "Low");
	EXPECT_EQ(std::format("{}", JobPriority::Normal), "Normal");
	EXPECT_EQ(std::format("{}", JobPriority::High), "High");
}

/**
 * @brief Test that the priorities order as their urgency: the job system's heap relies on it
 */
TEST(JobPriorityTest, Order_FollowsTheUrgency) {
	EXPECT_LT(JobPriority::Low, JobPriority::Normal);
	EXPECT_LT(JobPriority::Normal, JobPriority::High);
}
