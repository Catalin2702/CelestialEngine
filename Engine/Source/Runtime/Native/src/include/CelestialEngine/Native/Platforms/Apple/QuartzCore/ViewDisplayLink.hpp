//
// Module: CelestialEngine/Engine/Source/Runtime/Native/Platforms/Apple/QuartzCore
// File: ViewDisplayLink.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-22
// Updated by: Catalin Chirosca
// Updated: 2026-12-22
//

#pragma once

#ifndef CE_NATIVE_APPLE_QUARTZCORE_VIEWDISPLAYLINK_HPP
#define CE_NATIVE_APPLE_QUARTZCORE_VIEWDISPLAYLINK_HPP

#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <chrono>
#include <memory>
#include <optional>

namespace NS {
class View;
}

namespace CE::Native {

/**
 * @struct DisplayLinkFrame
 * @brief The two instants of one display refresh, in seconds on the host clock (CACurrentMediaTime)
 */
struct DisplayLinkFrame {
	f64 vsync = 0.0_f64; ///< When the refresh that woke the link started
	f64 target = 0.0_f64; ///< When the next one starts: the frame begun now is shown from there
};

/**
 * @brief The instant a given fraction of the way through a refresh interval
 * @param frame The refresh, as the display link reported it
 * @param fraction 0 is the vsync itself, 1 the next one
 * @return f64 The instant, on the same clock as the frame
 */
[[nodiscard]] constexpr f64 TimeIntoFrame(const DisplayLinkFrame& frame, const f64 fraction) {
	return frame.vsync + (frame.target - frame.vsync) * fraction;
}

/**
 * @class ViewDisplayLink
 * @brief The display refreshes of the screen an NSView is on, delivered to a thread that waits for them
 * @details A CADisplayLink made by the view itself (NSView displayLinkWithTarget:selector:, macOS 14), so it follows
 *			the window from one screen to another and ticks at that screen's rate, ProMotion included - the job
 *			CVDisplayLink did before it was deprecated in macOS 15. The link fires on a run loop of its own thread:
 *			added to the main one, it could never fire while the main thread waits for it.
 *
 *			Not copyable and not movable: the link's target points into the object. Owners keep it in a unique_ptr
 */
class CE_APPLE_API ViewDisplayLink {
public:
	/**
	 * @brief Creates the link for the view and starts its thread
	 * @param view The view whose screen paces the link; call on the main thread, as every NSView method wants
	 */
	explicit ViewDisplayLink(NS::View& view);

	ViewDisplayLink(const ViewDisplayLink&) = delete;
	ViewDisplayLink(ViewDisplayLink&&) noexcept = delete;

	/**
	 * @brief Invalidates the link on its own thread and joins the thread
	 */
	~ViewDisplayLink();

public:
	ViewDisplayLink& operator = (const ViewDisplayLink&) = delete;
	ViewDisplayLink& operator = (ViewDisplayLink&&) noexcept = delete;

public:
	/**
	 * @brief Blocks until a refresh newer than the last one returned, or until the timeout
	 * @param timeout How long to wait at most: the link stops firing while the window is hidden or minimized
	 * @return std::optional<DisplayLinkFrame> The refresh, or nothing when the timeout ran out first
	 */
	[[nodiscard]] std::optional<DisplayLinkFrame> WaitForNextFrame(std::chrono::milliseconds timeout);

	/**
	 * @brief Stops or resumes the refreshes, keeping the link and its thread
	 * @param paused True stops the ticks: nothing waits for them while VSync is off
	 */
	void SetPaused(bool paused);

public:
	/**
	 * @brief The current instant on the clock DisplayLinkFrame uses
	 * @return f64 Seconds since an arbitrary origin (CACurrentMediaTime)
	 */
	[[nodiscard]] static f64 Now();

private:
	struct Impl;
	std::unique_ptr<Impl> _impl; ///< The Objective-C side: the link, its target, its thread and the last refresh
};

}

#endif //CE_NATIVE_APPLE_QUARTZCORE_VIEWDISPLAYLINK_HPP
