//
// Module: CelestialEngine/Engine/Source/Runtime/Core/RunLoop
// File: PacedRunLoop.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-01
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_RUNLOOP_PACEDRUNLOOP_HPP
#define CE_CORE_RUNLOOP_PACEDRUNLOOP_HPP

#include "CelestialEngine/Core/RunLoop/I_RunLoop.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Utility/Delegate/Dispatcher.hpp"

#include <chrono>


namespace CE::Core {

/**
 * @class PacedRunLoop
 * @brief A loop that owns its thread and sleeps between frames to hold a frame rate
 * @details Deliberately not under Platforms/: there is nothing platform-specific in it. The loop it replaced looked
 *			like a windowing concern, but draining the event queue happens inside the frame callback, so what was left
 *			is std::chrono and std::this_thread. The same loop drives every platform that owns its own thread.
 *
 *			The pacing sleeps rather than spins, and resynchronises instead of catching up: after a long frame it
 *			starts counting again from now, so a hitch costs one late frame rather than a burst of rushed ones
 */
class CE_CORE_API PacedRunLoop final: public I_RunLoop {
public:
	PacedRunLoop() = default;

	PacedRunLoop(const PacedRunLoop&) = delete;
	PacedRunLoop(PacedRunLoop&&) noexcept = delete;

	~PacedRunLoop() override = default;

public:
	PacedRunLoop& operator = (const PacedRunLoop&) = delete;
	PacedRunLoop& operator = (PacedRunLoop&&) noexcept = delete;

public:
	/**
	 * @brief Runs the loop on the calling thread until Stop: one frame per period of the target rate, sleeping in
	 *			between
	 * @details Fires the did-start delegate first; throws when no frame delegate is bound
	 */
	void Start() override;

	/**
	 * @brief Ends the loop after the current frame
	 */
	void Stop() override { _started = false; }

public:
	/**
	 * @brief Resumes the frames after a Pause
	 */
	void Run() override { _paused = false; }
	/**
	 * @brief Stops calling the frame delegate until Run; the loop keeps polling
	 */
	void Pause() override { _paused = true; }

	/**
	 * @brief Sets the frames per second the loop aims for
	 * @param framesPerSecond The target rate; 0 runs uncapped
	 */
	void SetTargetFrameRate(const u32 framesPerSecond) override { _targetFrameRate = framesPerSecond; }

public:
	/**
	 * @brief Sets what the loop calls every frame
	 * @param onFrame The frame delegate
	 */
	void SetFrameDelegate(const EventDelegate<>& onFrame) override { _onFrame.Bind(onFrame); }

	/**
	 * @brief Sets what the loop calls once it has started
	 * @param onDidStart The delegate
	 */
	void SetDidStartDelegate(const EventDelegate<>& onDidStart) override { _onDidStart.Bind(onDidStart); }

public:
	/**
	 * @brief Whether the loop is running
	 * @return bool True between Start and Stop
	 */
	[[nodiscard]] bool IsRunning() const override { return _started; }
	/**
	 * @brief Whether the loop is paused
	 * @return bool True between Pause and Run
	 */
	[[nodiscard]] bool IsPaused() const override { return _paused; }
	/**
	 * @brief The rate the loop aims for
	 * @return u32 The frames per second; 0 when uncapped
	 */
	[[nodiscard]] u32 GetTargetFrameRate() const override { return _targetFrameRate; }

private:
	static constexpr std::chrono::milliseconds _pausedFromPolling{8};

private:
	UnicastDispatcher<> _onFrame;
	UnicastDispatcher<> _onDidStart;

	bool _started = false;
	bool _paused = false;

	u32 _targetFrameRate = 0;
};

}

#endif //CE_CORE_RUNLOOP_PACEDRUNLOOP_HPP
