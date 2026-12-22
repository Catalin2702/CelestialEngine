//
// Module: CelestialEngine/Engine/Source/Runtime/Native/Platforms/Apple/QuartzCore
// File: ViewDisplayLink.mm
// Created by: Catalin Chirosca
// Created: 2026-12-22
// Updated by: Catalin Chirosca
// Updated: 2026-12-22
//

#include "CelestialEngine/Native/Platforms/Apple/QuartzCore/ViewDisplayLink.hpp"

#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>

#include <condition_variable>
#include <mutex>
#include <thread>


namespace {

/**
 * @struct LinkState
 * @brief What the link's thread writes and the waiting thread reads, under one mutex
 */
struct LinkState {
	std::mutex mutex;
	std::condition_variable ticked;

	u64 ticks = 0; ///< Refreshes seen so far
	u64 consumed = 0; ///< The count WaitForNextFrame last returned at
	CE::Native::DisplayLinkFrame last{};
};

}

/**
 * @brief The Objective-C object CADisplayLink calls: a target and a selector are all it accepts
 */
@interface CEViewDisplayLinkTarget: NSObject

/**
 * @brief Keeps the state the ticks are written into
 * @param state Owned by the ViewDisplayLink, which outlives the link
 */
- (instancetype)initWithState:(LinkState*)state;

/**
 * @brief Records one refresh and wakes the waiting thread
 * @param link The link that fired
 */
- (void)onDisplayLink:(CADisplayLink*)link;

@end

@implementation CEViewDisplayLinkTarget {
	LinkState* _state;
}

- (instancetype)initWithState:(LinkState*)state {
	if ((self) = [super init])
		_state = state;

	return self;
}

- (void)onDisplayLink:(CADisplayLink*)link {
	{
		std::lock_guard lock{_state->mutex};
		++_state->ticks;
		_state->last = {
			.vsync = link.timestamp,
			.target = link.targetTimestamp
		};
	}
	_state->ticked.notify_one();
}

@end

namespace CE::Native {

struct ViewDisplayLink::Impl {
	LinkState state;

	CEViewDisplayLinkTarget* target = nil;
	CADisplayLink* link = nil;

	CFRunLoopRef runLoop = nullptr; ///< The link thread's run loop, retained until the thread is joined
	std::thread thread;
};

ViewDisplayLink::ViewDisplayLink(NS::View& view): _impl{std::make_unique<Impl>()} {
	auto* const nsView = (__bridge NSView*)&view;

	_impl->target = [[CEViewDisplayLinkTarget alloc] initWithState:&_impl->state];
	_impl->link = [nsView displayLinkWithTarget:_impl->target selector:@selector(onDisplayLink:)];

	// Left to itself, the system picks the rate on a ProMotion display, and may pick less than it can scan. Asked
	// for the screen's maximum: the frames are meant to follow the display, not the system's guess
	NSScreen* const screen = nsView.window.screen ?: NSScreen.mainScreen;
	const auto maximum = static_cast<float>(screen.maximumFramesPerSecond);
	_impl->link.preferredFrameRateRange = CAFrameRateRangeMake(maximum, maximum, maximum);

	// The thread adds the link to its own run loop and runs it until the destructor stops it. The constructor waits
	// for the run loop to exist, so the destructor always has one to stop
	std::mutex startMutex;
	std::condition_variable started;
	bool running = false;

	_impl->thread = std::thread{[this, &startMutex, &started, &running] {
		@autoreleasepool {
			[_impl->link addToRunLoop:NSRunLoop.currentRunLoop forMode:NSRunLoopCommonModes];

			// Notified under the lock: the constructor returns as soon as it sees running, destroying the condition
			// variable, so a notify_one after the unlock could reach an object that is gone
			std::lock_guard lock{startMutex};
			_impl->runLoop = CFRunLoopGetCurrent();
			CFRetain(_impl->runLoop);
			running = true;
			started.notify_one();
		}

		CFRunLoopRun();
	}};

	std::unique_lock lock{startMutex};
	started.wait(lock, [&running] { return running; });
}

ViewDisplayLink::~ViewDisplayLink() {
	// CADisplayLink is not documented as safe to invalidate from another thread, so the run loop does it, then stops
	auto* const link = _impl->link;
	CFRunLoopPerformBlock(_impl->runLoop, kCFRunLoopCommonModes, ^{
		[link invalidate];
		CFRunLoopStop(CFRunLoopGetCurrent());
	});
	CFRunLoopWakeUp(_impl->runLoop);

	_impl->thread.join();
	CFRelease(_impl->runLoop);
}

std::optional<DisplayLinkFrame> ViewDisplayLink::WaitForNextFrame(const std::chrono::milliseconds timeout) {
	auto& state = _impl->state;

	std::unique_lock lock{state.mutex};
	if (not state.ticked.wait_for(lock, timeout, [&state] { return state.ticks != state.consumed; }))
		return std::nullopt;

	state.consumed = state.ticks;
	return state.last;
}

void ViewDisplayLink::SetPaused(const bool paused) {
	// On the link's run loop, like the invalidation: the link is that thread's object
	auto* const link = _impl->link;
	CFRunLoopPerformBlock(_impl->runLoop, kCFRunLoopCommonModes, ^{
		link.paused = paused;
	});
	CFRunLoopWakeUp(_impl->runLoop);
}

f64 ViewDisplayLink::Now() {
	return CACurrentMediaTime();
}

}