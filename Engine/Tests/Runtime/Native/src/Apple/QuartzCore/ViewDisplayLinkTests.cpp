//
// Module: CelestialEngine/Engine/Tests/Runtime/Native/Apple/QuartzCore
// File: ViewDisplayLinkTests.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-22
// Updated by: Catalin Chirosca
// Updated: 2026-12-22
//

#include "CelestialEngine/Native/Platforms/Apple/QuartzCore/ViewDisplayLink.hpp"

#include <AppKit/AppKit.hpp>

#include <gtest/gtest.h>

#include <chrono>

using CE::Native::DisplayLinkFrame;
using CE::Native::TimeIntoFrame;
using CE::Native::ViewDisplayLink;

using namespace std::chrono_literals;

namespace {

/**
 * @brief Test fixture owning a view that is in no window
 * @details A view outside a window is on no screen, so its link exists but never fires: that is the state of a hidden
 *			or minimised window, the one the timeout is for. A view in a window on screen would tick, but would need
 *			an NSApplication and a display, which a test run on CI has neither of
 */
class ViewDisplayLinkTest: public ::testing::Test {
protected:
	/**
	 * @brief Creates the view and an autorelease pool around the test
	 */
	void SetUp() override {
		_pool = NS::AutoreleasePool::alloc()->init();
		_view = NS::View::alloc()->init(CGRect{{0.0, 0.0}, {64.0, 64.0}});
	}

	/**
	 * @brief Releases the view, then drains the pool
	 */
	void TearDown() override {
		_view->release();
		_pool->release();
	}

protected:
	NS::AutoreleasePool* _pool = nullptr;
	NS::View* _view = nullptr;
};

}

/**
 * @test The start of the interval is the vsync itself
 */
TEST(ViewDisplayLinkFrameTest, TimeIntoFrameAtZeroIsTheVsync) {
	constexpr DisplayLinkFrame frame{.vsync = 10.0, .target = 10.5};

	EXPECT_DOUBLE_EQ(TimeIntoFrame(frame, 0.0), 10.0);
}

/**
 * @test The end of the interval is the next vsync, the target
 */
TEST(ViewDisplayLinkFrameTest, TimeIntoFrameAtOneIsTheTarget) {
	constexpr DisplayLinkFrame frame{.vsync = 10.0, .target = 10.5};

	EXPECT_DOUBLE_EQ(TimeIntoFrame(frame, 1.0), 10.5);
}

/**
 * @test The slot scales with the refresh rate: a quarter is 2.08 ms at 120 Hz and 4.17 ms at 60 Hz
 */
TEST(ViewDisplayLinkFrameTest, TimeIntoFrameFollowsTheRefreshRate) {
	constexpr DisplayLinkFrame at120{.vsync = 1.0, .target = 1.0 + 1.0 / 120.0};
	constexpr DisplayLinkFrame at60{.vsync = 1.0, .target = 1.0 + 1.0 / 60.0};

	EXPECT_NEAR(TimeIntoFrame(at120, 0.25) - 1.0, 0.25 / 120.0, 1e-12);
	EXPECT_NEAR(TimeIntoFrame(at60, 0.25) - 1.0, 0.25 / 60.0, 1e-12);
}

/**
 * @test TimeIntoFrame is usable at compile time, so the slot can be checked by a static_assert
 */
TEST(ViewDisplayLinkFrameTest, TimeIntoFrameIsConstexpr) {
	static_assert(TimeIntoFrame(DisplayLinkFrame{.vsync = 2.0, .target = 4.0}, 0.5) == 3.0);
	SUCCEED();
}

/**
 * @test Now reads the clock the frames use: it moves forward
 */
TEST(ViewDisplayLinkFrameTest, NowMovesForward) {
	const auto first = ViewDisplayLink::Now();
	const auto second = ViewDisplayLink::Now();

	EXPECT_GT(first, 0.0);
	EXPECT_GE(second, first);
}

/**
 * @test Creating and destroying the link returns: the destructor stops the run loop and joins the thread
 */
TEST_F(ViewDisplayLinkTest, CreateAndDestroyDoesNotHang) {
	{
		const ViewDisplayLink link{*_view};
	}
	SUCCEED();
}

/**
 * @test A link that does not fire makes the wait give up after the timeout instead of blocking the frame forever
 */
TEST_F(ViewDisplayLinkTest, WaitTimesOutWhenTheViewIsOnNoScreen) {
	ViewDisplayLink link{*_view};

	const auto start = std::chrono::steady_clock::now();
	const auto frame = link.WaitForNextFrame(20ms);
	const auto waited = std::chrono::steady_clock::now() - start;

	EXPECT_FALSE(frame.has_value());
	EXPECT_GE(waited, 20ms);
	EXPECT_LT(waited, 1s);
}

/**
 * @test Pausing and resuming, in any order and any number of times, neither hangs nor breaks the destructor
 */
TEST_F(ViewDisplayLinkTest, PauseAndResumeAreSafe) {
	ViewDisplayLink link{*_view};

	link.SetPaused(true);
	link.SetPaused(true);
	link.SetPaused(false);
	link.SetPaused(true);

	EXPECT_FALSE(link.WaitForNextFrame(5ms).has_value());
}

/**
 * @test Two links on the same view are independent: each has its own target and thread
 */
TEST_F(ViewDisplayLinkTest, TwoLinksOnOneViewCoexist) {
	ViewDisplayLink first{*_view};
	ViewDisplayLink second{*_view};

	EXPECT_FALSE(first.WaitForNextFrame(5ms).has_value());
	EXPECT_FALSE(second.WaitForNextFrame(5ms).has_value());
}
