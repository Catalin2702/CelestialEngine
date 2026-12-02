//
// Module: CelestialEngine/Engine/Tests/Runtime/Async
// File: AsyncHeadersTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

// The Async umbrella has to compile with nothing included before it.
#include <CelestialEngine/Async/Async.hpp>

#include <gtest/gtest.h>

#include <type_traits>

/**
 * @brief Test that the Async umbrella exposes the module's types
 */
TEST(AsyncHeadersTest, Umbrella_ExposesTheModule) {
	EXPECT_TRUE(std::is_class_v<CE::Async::JobSystem>);
	EXPECT_TRUE(std::is_class_v<CE::Async::JobHandle>);
	EXPECT_TRUE(std::is_enum_v<CE::Async::JobPriority>);
	EXPECT_TRUE(std::is_class_v<CE::Async::MainThreadQueue>);
}

/**
 * @brief Test that Async stays generic: it reaches neither the file system nor the logger
 * @details The include guards are how the umbrella would let them in. IO builds on Async, never the other way round.
 */
TEST(AsyncHeadersTest, Umbrella_PullsInNoOtherModule) {
#ifdef CE_IO_FILESYSTEM_FILESYSTEM_HPP
	FAIL() << "Async/Async.hpp pulled in IO's FileSystem.hpp";
#endif
#ifdef SPDLOG_VERSION
	FAIL() << "Async/Async.hpp pulled in spdlog";
#endif
	SUCCEED();
}

/**
 * @brief Test that the handles are move-only, like the jobs they stand for, and the shared objects are not even movable
 */
TEST(AsyncHeadersTest, Types_HaveTheirOwnershipRules) {
	EXPECT_FALSE(std::is_copy_constructible_v<CE::Async::JobHandle>);
	EXPECT_TRUE(std::is_nothrow_move_constructible_v<CE::Async::JobHandle>);
	EXPECT_TRUE(std::is_nothrow_move_assignable_v<CE::Async::JobHandle>);

	EXPECT_FALSE(std::is_move_constructible_v<CE::Async::JobSystem>);
	EXPECT_FALSE(std::is_move_constructible_v<CE::Async::MainThreadQueue>);
}
