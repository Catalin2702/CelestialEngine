//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Application
// File: Application.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_APPLICATION_APPLICATION_HPP
#define CE_CORE_APPLICATION_APPLICATION_HPP

#include "CelestialEngine/Core/Hub/Events/I_EventHubDispatcher.hpp"
#include "CelestialEngine/Core/Layers/LayerStack.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"

#include <array>
#include <memory>

namespace CE::Async {
class JobSystem;
class MainThreadQueue;
}

namespace CE::IO {
class AsyncFileReader;
}

namespace CE::Core {

class I_ApplicationClient;
class I_ImGuiLayer;
class I_Platform;
class I_Renderer;
class I_RunLoop;
class I_Window;

/**
 * @class Application
 * @brief The one application class, whatever the platform
 * @details What used to be one application class per windowing backend. Their public surfaces were already the same
 *			twelve overrides; what kept them apart was owning concrete window and context types, and owning the frame
 *			loop itself. Both are now held behind interfaces, so a single concrete class serves every backend and the
 *			polymorphism lives in the pieces rather than in the application.
 *
 *			The members are unique_ptr because the implementations are chosen at runtime, but nothing outside the
 *			member list ever handles a pointer: the accessors hand out references, and the class uses those on itself
 */
class CE_CORE_API Application {
	using Clock = std::chrono::steady_clock;
	using TimePoint = std::chrono::time_point<Clock>;

	/// @brief Names the slots of _eventHubHandlers, so a subscription and its unsubscription cannot drift apart
	enum EventHubSubscription: u8 {
		_WindowClose = 0,
		_WindowResize,
		_VSyncChange,

		_EventHubSubscriptionCount
	};

public:
	/**
	 * @brief Builds the application around the client that gives it its content
	 * @param client What this executable adds to the engine; must not be null. Owned from here on
	 * @details Reads the client's ApplicationSpecification here, the one moment before anything depends on it. The
	 *			client's OnInit waits for the platform to be ready, like the window and the renderer it needs
	 */
	explicit Application(std::unique_ptr<I_ApplicationClient> client);

	Application(const Application&) = delete;
	Application(Application&&) noexcept = delete;

	/**
	 * @brief A safety net for an application never started or whose Start unwound: ends it, reporting a teardown that throws
	 */
	virtual ~Application();

public:
	Application& operator = (const Application&) = delete;
	Application& operator = (Application&&) noexcept = delete;
public:
	/**
	 * @brief Adds a layer to the layer stack
	 * @param layer Pointer to the layer to add
	 * @details Layers are updated and receive events in the order they are pushed
	 */
	virtual void PushLayer(const std::shared_ptr<I_Layer>& layer);

	/**
	 * @brief Adds an overlay to the layer stack
	 * @param overlay Pointer to the overlay layer to add
	 * @details Overlays are rendered on top of regular layers and receive
	 *			events before regular layers
	 */
	virtual void PushOverlay(const std::shared_ptr<I_Layer>& overlay);

	/**
	 * @brief Removes a layer from the layer stack
	 * @param layer Pointer to the layer to remove
	 * @details Delegates to LayerStack::PopLayer, which removes the layer
	 *			from the stack and calls its OnDetach method
	 */
	virtual void PopLayer(const std::shared_ptr<I_Layer>& layer);

	/**
	 * @brief Removes an overlay from the layer stack
	 * @param overlay Pointer to the overlay layer to remove
	 * @details Delegates to LayerStack::PopOverlay, which removes the overlay
	 *			from the stack and calls its OnDetach method
	 */
	virtual void PopOverlay(const std::shared_ptr<I_Layer>& overlay);

	/**
	 * @brief Replaces a layer (or overlay) in the layer stack with a new one
	 * @param oldLayer Pointer to the layer to replace
	 * @param newLayer Pointer to the layer that takes its place
	 * @details Delegates to LayerStack::ReplaceLayer, which keeps the entry at its original index, calling the old
	 *			layer's OnDetach before the new layer's OnAttach
	 */
	virtual void ReplaceLayer(const std::shared_ptr<I_Layer>& oldLayer, const std::shared_ptr<I_Layer>& newLayer);


public:
	/**
	 * @brief Hands the thread of control to the run loop; returns when the loop ends
	 */
	void Start();

	/**
	 * @brief Tears the application down: client's OnShutdown, subscriptions, layers, ImGui layer, input
	 * @details Idempotent: reached once when Start returns and once from the destructor
	 */
	void End();

	/**
	 * @brief One frame: simulate, render, present
	 */
	void Tick(f32 deltaTime);

	/**
	 * @brief Resumes the run loop after a Pause
	 */
	void Run() const;
	/**
	 * @brief Pauses the run loop: no frame runs until Run
	 */
	void Pause() const;

	/**
	 * @brief Binds the run loop's frame and loop-started delegates and applies the configured VSync
	 */
	void Init();

	/**
	 * @brief Asks for the ImGui overlay: built at once when the renderer exists, otherwise as soon as the platform is
	 *			ready
	 */
	void InitImguiLayer();

public:
	/**
	 * @brief Starts or stops the run loop
	 * @param running False stops the loop; true sets its target frame rate from VSync and runs it
	 */
	void SetRunning(bool running) const;

	/**
	 * @brief Installs the ImGui layer as an overlay, replacing the previous one
	 * @param imguiLayer The layer to install; a null one is ignored with a warning
	 */
	void SetImGuiLayer(const std::shared_ptr<I_ImGuiLayer>& imguiLayer);

	/**
	 * @brief Removes the ImGui layer, if any: unsubscribes it from the hub, then pops it from the stack
	 */
	void RemoveImGuiLayer();

public:
	/**
	 * @brief The window, read-only
	 * @return const I_Window& The application's window
	 */
	[[nodiscard]] const I_Window& GetWindow() const { return *_window; }
	/**
	 * @brief The window
	 * @return I_Window& The application's window
	 */
	[[nodiscard]] I_Window& GetWindow() { return *_window; }

	/**
	 * @brief The renderer, read-only
	 * @return const I_Renderer& The application's renderer
	 */
	[[nodiscard]] const I_Renderer& GetRenderer() const { return *_renderer; }
	/**
	 * @brief The renderer, which layers draw and create GPU resources with
	 * @return I_Renderer& The application's renderer
	 */
	[[nodiscard]] I_Renderer& GetRenderer() { return *_renderer; }

	/**
	 * @brief The run loop, read-only
	 * @return const I_RunLoop& The loop that paces the frames
	 */
	[[nodiscard]] const I_RunLoop& GetRunLoop() const { return *_runLoop; }
	/**
	 * @brief The run loop
	 * @return I_RunLoop& The loop that paces the frames
	 */
	[[nodiscard]] I_RunLoop& GetRunLoop() { return *_runLoop; }

	/**
	 * @brief The event hub, read-only
	 * @return const I_EventHubDispatcher& The dispatcher every event goes through
	 */
	[[nodiscard]] const I_EventHubDispatcher& GetEventHubDispatcher() const { return *_dispatcher; }
	/**
	 * @brief The event hub, to subscribe to
	 * @return I_EventHubDispatcher& The dispatcher every event goes through
	 */
	[[nodiscard]] I_EventHubDispatcher& GetEventHubDispatcher() { return *_dispatcher; }

	// Declared, not included, here: Core's public headers include neither Async nor IO, and a client that calls these
	// already has both through CE_Engine

	/**
	 * @brief The queue the main thread drains twice a Tick, at its start and after the present: where every completion
	 *			lands, and where anything else meant for the main thread can be posted from any thread
	 */
	[[nodiscard]] const Async::MainThreadQueue& GetMainThreadQueue() const { return *_mainThreadQueue; }
	/**
	 * @brief The queue the main thread drains twice a Tick, to post to
	 * @return Async::MainThreadQueue& Where every completion lands
	 */
	[[nodiscard]] Async::MainThreadQueue& GetMainThreadQueue() { return *_mainThreadQueue; }

	/**
	 * @brief The workers for computation - decoding, building data - whose completions run in the next Drain of the
	 *			Tick
	 */
	[[nodiscard]] const Async::JobSystem& GetJobSystem() const { return *_jobSystem; }
	/**
	 * @brief The compute workers, to submit jobs to
	 * @return Async::JobSystem& The workers for decoding and building data
	 */
	[[nodiscard]] Async::JobSystem& GetJobSystem() { return *_jobSystem; }

	/**
	 * @brief Reads files on threads of its own, so a wait on the disk never holds the job system's workers
	 */
	[[nodiscard]] const IO::AsyncFileReader& GetFileReader() const { return *_fileReader; }
	/**
	 * @brief The file reader, to read files with
	 * @return IO::AsyncFileReader& The reader with threads of its own
	 */
	[[nodiscard]] IO::AsyncFileReader& GetFileReader() { return *_fileReader; }

	/**
	 * @brief The one application that exists
	 * @return Application& The application; asserts when none was created
	 */
	[[nodiscard]] static Application& Get();
	/**
	 * @brief The one application that exists, read-only
	 * @return const Application& The application; asserts when none was created
	 */
	[[nodiscard]] static const Application& GetConst();

protected:
	/**
	 * @brief Subscribes the application's handlers to the window-close, window-resize and VSync channels of the hub
	 */
	void _SubscribeToEventHubDispatcher();

	/**
	 * @brief Unsubscribes the handlers that _SubscribeToEventHubDispatcher added
	 */
	void _UnsubscribeFromEventHubDispatcher();

protected:
	/**
	 * @brief Lets the platform and the window connect their native callbacks to the hub
	 */
	void _SetEventHubDispatcher() const;

private:
	/**
	 * @brief Restarts the frame timer, so the next delta does not count the time spent before it
	 */
	void _ResetDeltaTime() const;
	/**
	 * @brief Brings up the input state and connects the window and the platform to the hub
	 */
	void _InitWindow();

	/**
	 * @brief Makes the OpenGL context current where the window offers one, then builds the renderer on the window's
	 *			surface
	 */
	void _InitRenderer();

	/**
	 * @brief Builds everything that needs a live window, once the platform says there is one
	 * @details Bound to I_Platform::onReadyDispatcher and fired from Start(). This used to be the tail of the
	 *			constructor, which worked only where a window is usable the moment it is constructed; a platform that
	 *			has to finish launching first is not, so the work moved to the moment every backend can name
	 */
	void _OnPlatformReady();

	/**
	 * @brief Builds the ImGui layer the configured graphics API needs
	 * @details Split from InitImguiLayer because the two answer different questions: that one is the client asking
	 *			for an overlay, this one is the engine having something to build it against
	 */
	void _MakeImGuiLayer();

private:
	/**
	 * @brief The run loop's frame delegate: measures the delta and runs one Tick, inside an autorelease pool on macOS
	 */
	void _OnFrame();

	/**
	 * @brief The run loop's loop-started delegate: shows the window once the loop is up
	 */
	void _OnLoopStarted() const;

	/**
	 * @brief Draws the frame: the layers' scene pass, then the ImGui frame with every layer's UI and the render event
	 * @param deltaTime The seconds since the previous frame
	 */
	void _RenderFrame(f32 deltaTime);

	/**
	 * @brief Stops the run loop, which ends the application once the frame is over
	 * @param event The close event, consumed
	 */
	void _OnWindowClose(const Events::WindowCloseEvent& event) const;

	/**
	 * @brief Resizes the renderer to the window's frame size and re-measures the present pacing; ignored while there is no
	 *			renderer
	 * @param event The resize event
	 */
	void _OnWindowResize(const Events::WindowResizeEvent& event) const;

	/**
	 * @brief Applies the new VSync state to the run loop's target rate and to the present pacing
	 * @param event The VSync event, consumed
	 */
	void _OnVSyncChange(const Events::VSyncEvent& event) const;

	/**
	 * @brief Works out what the run loop should be told to aim for
	 * @return u32 Frames per second, or 0 to let the loop run as fast as presentation allows
	 */
	[[nodiscard]] static u32 _TargetFrameRate(bool vsync);

	/**
	 * @brief Tells the backend how far apart to hold successive frames, where it can
	 * @details Asked only of the backends that can do it, and silently skipped by the rest. It is the answer to
	 *			wanting a high frame rate without tearing: VSync blocks the loop on the display, presenting as soon as
	 *			possible tears, and this holds each frame back without blocking anything
	 */
	void _ApplyPresentPacing(bool vsync) const;

public:
	/**
	 * @brief Switches presentation between waiting for the display's refresh and running free
	 * @details Not just a call through to the renderer: the run loop's pacing and every layer that shows the frame
	 *			rate have to learn about the change too, so it is announced on the hub and _OnVSyncChange does the
	 *			retargeting. That announcement used to come from the render context, which no longer exists
	 */
	void SetVSync(bool enabled) const;

protected:
	std::unique_ptr<I_EventHubDispatcher> _dispatcher;

private:
	static std::atomic<Application*> _instance; ///< Singleton application instance

	std::unique_ptr<I_Platform> _platform;
	std::unique_ptr<I_Window> _window;
	std::unique_ptr<I_Renderer> _renderer;
	std::unique_ptr<I_RunLoop> _runLoop;

	/// @brief The executable's own content, behind the one interface the engine knows it by.
	/// @details Declared after _renderer on purpose: members are destroyed in reverse order, so the client - and anything
	///			 it might still hold - goes before the device that created it
	std::unique_ptr<I_ApplicationClient> _client;

	/// @brief Where the workers of the two below post their completions; drained at the start of Tick and after the present
	std::unique_ptr<Async::MainThreadQueue> _mainThreadQueue;
	std::unique_ptr<Async::JobSystem> _jobSystem; ///< The computation workers, see GetJobSystem
	std::unique_ptr<IO::AsyncFileReader> _fileReader; ///< The reading workers, see GetFileReader

	std::weak_ptr<I_ImGuiLayer> _imguiLayer;

	std::array<u32, _EventHubSubscriptionCount> _eventHubHandlers{}; ///< Hub subscription tokens, indexed by the enum above

	mutable std::atomic<TimePoint> _lastFrameTime = Clock::now(); ///< Timestamp of the last frame for delta time calculation
	LayerStack _layerStack; ///< Stack of layers and overlays

	/// @brief Set by InitImguiLayer when it is called before the renderer exists - the normal case, since the
	///		   constructor asks for the overlay (when the client's specification wants one) before the platform is up
	bool _imguiLayerRequested = false;

	/// @brief True between the client's OnInit and its OnShutdown, so OnShutdown runs once, and only after an OnInit
	bool _clientInitialized = false;

	/// @brief True once End() has torn the application down, so a second call does nothing
	/// @details Not derived from the run loop: End() runs precisely because the loop has already stopped, so asking
	///			 the loop whether it is running would make the first call the one that gets skipped
	bool _ended = false;
};

}

#endif //CE_CORE_APPLICATION_APPLICATION_HPP
