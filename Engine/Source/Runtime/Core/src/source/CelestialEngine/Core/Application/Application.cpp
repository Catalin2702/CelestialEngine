//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Application
// File: Application.cpp
// Created by: Catalin Chirosca
// Created: 2026-09-02
// Updated by: Catalin Chirosca
// Updated: 2026-12-19
//

#include "CelestialEngine/Core/Application/Application.hpp"

#include "CelestialEngine/Async/Async.hpp"
#include "CelestialEngine/Core/Config/Config.hpp"
#include "CelestialEngine/Core/Core.hpp"
#include "CelestialEngine/IO/Async/AsyncFileReader.hpp"
#include "CelestialEngine/RHI/Device/I_GraphicDevice.hpp"
#include "CelestialEngine/RHI/Pipeline/I_PipelineCache.hpp"
#include "CelestialEngine/Tools/Tools.hpp"
#include "CelestialEngine/Utility/Utility.hpp"

#if CE_RENDER_METAL
	#include "CelestialEngine/Core/Layers/ImGui/Platforms/Mac/Metal/ImGuiMetalLayer.hpp"
	#include "CelestialEngine/RHI/Swapchain/Platforms/Mac/Metal/MetalSwapchain.hpp"
#endif

// The pool is the platform's, not Metal's: AppKit autoreleases on every macOS frame, GLFW's NSWindow included
#if CE_PLATFORM_MACOS
	#include "CelestialEngine/Native/Platforms/Apple/MetalCpp/Foundation/NsAutoreleasePool.hpp"
#endif

#include "CelestialEngine/Types/Math/Glm.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <thread>
#include <utility>


namespace CE::Core {

namespace {

/**
 * @brief A copy each time (Config hands out no references, see Config.hpp); called a handful of times outside the frame
 *			loop
 */
Types::WindowProps Props() { return Config::GetWindowProps(); }

// Two: one disk is kept busy by a couple of requests in flight, and a slow read (a large file, a cold cache) does not
// hold up a small one queued behind it
constexpr u32 FileReaderWorkerCount = 2;

/**
 * @brief Every core but one, the main thread's: computation scales with the cores, and the main thread has a frame to
 *			run. hardware_concurrency may answer 0 when it cannot tell, hence the floor of one
 * @return u32 The number of workers
 */
u32 JobWorkerCount() {
	const u32 cores = std::thread::hardware_concurrency();
	return cores > 1 ? cores - 1 : 1;
}

}

std::atomic<Application*> Application::_instance = nullptr;

Application::Application(std::unique_ptr<I_ApplicationClient> client):
	_dispatcher(I_EventHubDispatcher::MakeEventHubDispatcher(Props().windowApi)),
	_platform(I_Platform::MakePlatform(Props().windowApi)),
	_window(I_Window::MakeWindow(*_platform)),
	_runLoop(I_RunLoop::MakeRunLoop(*_platform)),
	_client(std::move(client)),
	_mainThreadQueue(std::make_unique<Async::MainThreadQueue>()),
	_jobSystem(std::make_unique<Async::JobSystem>(JobWorkerCount(), *_mainThreadQueue)),
	_fileReader(std::make_unique<IO::AsyncFileReader>(FileReaderWorkerCount, *_mainThreadQueue))
{
	assert(_instance == nullptr and "Application::Application: An application already exists!");

	if (not _client) [[unlikely]] {
		constexpr auto error = "Application::Application: No client! CE::CreateApplicationClient must return one.";
		CE_CORE_ERROR(error);
		throw std::invalid_argument(error);
	}

	// Published before the init steps because they reach back through Get(); a throw from any of them has to clear it
	// by hand, since the destructor - which is what normally resets it - never runs for an object whose constructor
	// did not complete
	_instance = this;

	try {
		_InitWindow();

		// The window, the renderer and the rest of the setup wait for the platform to say it has a usable window -
		// see _OnPlatformReady. Immediate wherever the window is usable at once, and deferred wherever the platform has
		// to finish launching first - which cannot happen while this constructor is still running
		_platform->onReadyDispatcher.Bind(EventDelegate<>::FromMethod<Application, &Application::_OnPlatformReady>(this));

		// Only recorded here: the overlay is built once the renderer exists, right after the client's OnInit
		if (_client->GetSpecification().imguiOverlay)
			InitImguiLayer();
	}
	catch (...) {
		_instance = nullptr;
		throw;
	}
}

// Only the logging in the handlers below could still throw, and nothing is left to catch it there
Application::~Application() { // NOLINT(bugprone-exception-escape)
	// A safety net, not the normal path: Start() ends the application when its loop returns. This covers an
	// application that was built and never started, or one whose Start() unwound. Nothing may escape a destructor, so a
	// teardown that throws is reported instead of turning into std::terminate
	try {
		End();
	}
	catch ([[maybe_unused]] const std::exception& exception) {
		CE_CORE_ERROR("Application::~Application: The teardown threw: {}", exception.what());
	}
	catch (...) {
		CE_CORE_ERROR("Application::~Application: The teardown threw an unknown exception!");
	}

	_instance = nullptr;
}

void Application::PushLayer(const std::shared_ptr<I_Layer>& layer) {
	_layerStack.PushLayer(layer);
}

void Application::PushOverlay(const std::shared_ptr<I_Layer>& overlay) {
	_layerStack.PushOverlay(overlay);
}

void Application::PopLayer(const std::shared_ptr<I_Layer>& layer) {
	_layerStack.PopLayer(layer);
}

void Application::PopOverlay(const std::shared_ptr<I_Layer>& overlay) {
	_layerStack.PopOverlay(overlay);
}

void Application::ReplaceLayer(const std::shared_ptr<I_Layer>& oldLayer, const std::shared_ptr<I_Layer>& newLayer) {
	_layerStack.ReplaceLayer(oldLayer, newLayer);
}

Application& Application::Get() {
	assert(_instance != nullptr and "Application::Get: no application exists - did you forget to create one?");
	return *_instance;
}

const Application& Application::GetConst() {
	return Get();
}

void Application::Start() {
	// Brings the windowing backend up and fires onReadyDispatcher, which is what actually creates the window and the
	// renderer. Here rather than in the constructor because a backend may only reach that point once it has finished
	// launching, and everything below needs a window that exists
	_platform->Prepare();

	SetRunning(true);

	// Reset the clock last, so the first frame's delta measures a frame and not the whole of initialisation
	_ResetDeltaTime();

	// Blocking: the loop owns the thread from here and calls _OnFrame until Stop(). Nothing below runs until it ends
	_runLoop->Start();

	End();
}

void Application::End() {
	// Reachable twice - once when Start() returns, once from the destructor - so it has to be idempotent. The guard is
	// a flag of its own and not _runLoop->IsRunning(): by the time End() runs the loop has already stopped, whether it
	// was Stop() from a close event or Start() simply returning, so keying on the loop would skip the real teardown
	// and leave every subscription and the ImGui layer alive
	if (std::exchange(_ended, true))
		return;

	// Pause before Stop so a display-driven loop tears its pacing source down before the loop itself goes away
	_runLoop->Pause();
	_runLoop->Stop();

	// The client goes first, while everything it may still reach - layers, hub, renderer, window - is alive
	if (std::exchange(_clientInitialized, false))
		_client->OnShutdown(*this);

	_UnsubscribeFromEventHubDispatcher();
	Input::Shutdown();

	// Detaches every remaining layer while the window, and whatever device state hangs off it, is still alive
	_layerStack.Clear();

	// The pipelines built since the startup. No renderer when the application ends before its platform was ready
	if (_renderer)
		_renderer->GetGraphicDevice().GetPipelineCache().Save();
}

void Application::Tick(const f32 deltaTime) {
	// First thing in the frame: what the workers finished since the last one reaches its owner before anyone updates,
	// on this thread - so a completion may create GPU resources and touch layers without a lock
	_mainThreadQueue->Drain();

	Events::AppTickEvent tickEvent{deltaTime};
	_dispatcher->DispatchAppTickEvent(tickEvent);

	// Before the layers, and outside the loop over them: the client may change the stack here
	if (_clientInitialized) [[likely]]
		_client->OnUpdate(*this, deltaTime);

	for (const auto& layer: _layerStack)
		layer->OnUpdate();

	Events::AppUpdateEvent updateEvent{};
	_dispatcher->DispatchAppUpdateEvent(updateEvent);

	// A false here is a minimised or zero-sized window: skip the frame, never the event pump below, or the window
	// could never be restored
	if (_renderer->BeginFrame()) {
		_RenderFrame(deltaTime);
		_renderer->EndFrame();
	}

	// Again once the frame is presented: what finished while it was being built - during the wait for the drawable, the
	// recording, the present - runs now instead of a whole frame later. A coroutine that awaits twice gets twice the
	// benefit, and its texture shows up in the very next frame
	_mainThreadQueue->Drain();

	// Clear this frame's input transitions BEFORE pumping: the events drained below belong to the next frame, so they
	// have to land on a clean transition state
	Input::EndFrame();
	_platform->PollEvents();
}

void Application::Run() const {
	_runLoop->Run();
}

void Application::Pause() const {
	_runLoop->Pause();
}

void Application::Init() {
	_runLoop->SetFrameDelegate(EventDelegate<>::FromMethod<Application, &Application::_OnFrame>(this));
	_runLoop->SetDidStartDelegate(EventDelegate<>::FromConstMethod<Application, &Application::_OnLoopStarted>(this));

	SetVSync(Props().VSync);
}

void Application::InitImguiLayer() {
	// Deferred, not built: an ImGui layer is attached as soon as it is created, and attaching it runs its _Init, which
	// asks the renderer for a device. The constructor calls this - when the client's specification asks for the
	// overlay - before the platform is up, so at this point there is no renderer yet
	if (not _renderer) {
		_imguiLayerRequested = true;
		return;
	}

	_MakeImGuiLayer();
}

void Application::_MakeImGuiLayer() {
	// One layer per backend, and the choice belongs here rather than to a factory of its own: the ImGui backends are
	// third party and each wants the concrete window and the concrete device, so a layer that does not match the API
	// cannot be built at all
	switch (Props().graphicsApi) {
#if CE_RENDER_OPENGL
		case Types::GraphicsApi::OpenGL:
			SetImGuiLayer(std::make_shared<ImGuiOpenGlLayer>());
			return;
#endif

#if CE_RENDER_METAL
		case Types::GraphicsApi::Metal:
			SetImGuiLayer(std::make_shared<ImGuiMetalLayer>());
			return;
#endif

		default:
			CE_CORE_WARN("Application::InitImguiLayer: no ImGui layer for {} yet; the application runs without one.", Props().graphicsApi);
	}
}

void Application::SetRunning(const bool running) const {
	if (not running) {
		_runLoop->Stop();
		return;
	}

	_runLoop->SetTargetFrameRate(_TargetFrameRate(Props().VSync));
	_ApplyPresentPacing(Props().VSync);

	_runLoop->Run();
}

void Application::SetImGuiLayer(const std::shared_ptr<I_ImGuiLayer>& imguiLayer) {
	if (not imguiLayer) [[unlikely]] {
		CE_CORE_WARN("Application::SetImGuiLayer: Provided ImGui layer is null. Ignoring.");
		return;
	}

	if (const auto oldLayer = _imguiLayer.lock())
		ReplaceLayer(oldLayer, imguiLayer);
	else
		PushOverlay(imguiLayer);

	imguiLayer->SubscribeToEventHub(*_dispatcher);
	_imguiLayer = imguiLayer;
}

void Application::RemoveImGuiLayer() {
	const auto imguiLayer = _imguiLayer.lock();
	if (not imguiLayer)
		return;

	// Unsubscribe before the layer leaves the stack: its delegates point at it, and PopOverlay may drop the last
	// owning reference
	imguiLayer->UnsubscribeFromEventHub();
	PopOverlay(imguiLayer);

	_imguiLayer.reset();
}

void Application::_SubscribeToEventHubDispatcher() {
	auto& windowEventHub = _dispatcher->GetWindowEventHub();
	auto& [onChangeVSyncDispatcher] = _dispatcher->GetRenderEventHub();

	_eventHubHandlers[_WindowClose] = windowEventHub.onCloseMulticastDispatcher.Subscribe(
		EventDelegate<Events::WindowCloseEvent&>::FromConstMethod<Application, &Application::_OnWindowClose>(this));
	_eventHubHandlers[_WindowResize] = windowEventHub.onResizeMulticastDispatcher.Subscribe(
		EventDelegate<Events::WindowResizeEvent&>::FromConstMethod<Application, &Application::_OnWindowResize>(this));
	_eventHubHandlers[_VSyncChange] = onChangeVSyncDispatcher.Subscribe(
		EventDelegate<Events::VSyncEvent&>::FromConstMethod<Application, &Application::_OnVSyncChange>(this));

	Input::SubscribeToHub(_dispatcher->GetKeyboardEventHub(), _dispatcher->GetMouseEventHub(), windowEventHub);
}

void Application::_UnsubscribeFromEventHubDispatcher() {
	_dispatcher->GetWindowEventHub().onCloseMulticastDispatcher.Unsubscribe(_eventHubHandlers[_WindowClose]);
	_dispatcher->GetWindowEventHub().onResizeMulticastDispatcher.Unsubscribe(_eventHubHandlers[_WindowResize]);
	_dispatcher->GetRenderEventHub().onChangeVSyncDispatcher.Unsubscribe(_eventHubHandlers[_VSyncChange]);

	// Before End() runs Input::Shutdown: closing the window afterwards still fires focus-lost into the hub, and a
	// delegate left behind would write into the deleted input state
	Input::UnsubscribeFromHub(_dispatcher->GetKeyboardEventHub(), _dispatcher->GetMouseEventHub(), _dispatcher->GetWindowEventHub());

	_eventHubHandlers = {};
}

void Application::_SetEventHubDispatcher() const {
	// Each backend wires its own raw callbacks: the translation shapes differ, and only the backend knows its own
	_platform->ConnectToEventHub(*_dispatcher);
	_window->ConnectToEventHub(*_dispatcher);
}

void Application::_ResetDeltaTime() const {
	_lastFrameTime.store(Clock::now());
}

void Application::_InitWindow() {
	// Input must exist before the subscriptions below: the state it owns has to be the hub's first subscriber, so it
	// has already updated when every other handler runs
	Input::Init();
	Input::BindWindow(_window.get());

	_SetEventHubDispatcher();
	_SubscribeToEventHubDispatcher();
}

void Application::_OnPlatformReady() {
	// A no-op wherever the window was already usable at construction, which is every backend that does not have to
	// wait for its platform to finish launching
	_window->Init();

	_InitRenderer();

	// Before the ImGui layer, because it binds the run loop's delegates and pushes the configured VSync into the
	// renderer that _InitRenderer has just built
	Init();

	// The window and the renderer exist now, which is what OnInit promises the client. Marked initialised only once
	// OnInit has returned: a client whose OnInit threw gets no OnShutdown
	_client->OnInit(*this);
	_clientInitialized = true;

	if (std::exchange(_imguiLayerRequested, false))
		_MakeImGuiLayer();

	// The renderer's pipelines and the client's are built, and no frame has started: writing them down now delays
	// nothing on screen, and they survive a run that never reaches End - a crash, or the debugger's stop button
	_renderer->GetGraphicDevice().GetPipelineCache().Save();
}

void Application::_InitRenderer() {
	// Some backends bind their device state to the calling thread and nothing else makes it current; the rest have no
	// such notion. That is why this is asked of the surface rather than of the window: the ones that need it are
	// exactly the ones that offer it, so the question answers itself
#if CE_RENDER_OPENGL
	if (auto* const surface = dynamic_cast<RHI::I_OpenGlSurface*>(_window.get()))
		surface->MakeContextCurrent();
#endif

	_renderer = I_Renderer::MakeRenderer(*_window, Props().graphicsApi);
	_renderer->SetClearColor(Types::SrgbToLinear(glm::vec4{
		0.1_f32, 0.1_f32, 0.1_f32, 1.0_f32
	}));
}

void Application::_OnFrame() {
#if CE_PLATFORM_MACOS
	const Native::NsAutoreleasePool framePool;
#endif

	const auto now = std::chrono::steady_clock::now();
	const auto deltaTime = std::chrono::duration<f32>(now - _lastFrameTime.load()).count();
	_lastFrameTime.store(now);

	Tick(deltaTime);
}

void Application::_OnLoopStarted() const {
	// Revealed from inside the loop rather than from the constructor: a backend need not have a usable window before
	// its run loop is up, and showing one early is the difference between a window and a hang
	_window->Show();
}

void Application::_RenderFrame(const f32 deltaTime) {
	_renderer->BeginPass();

	// Every layer records its own draws while the pass is open, bottom of the stack first: the order of the stack is
	// the order things land on screen
	for (const auto& layer: _layerStack)
		layer->OnRenderScene(*_renderer);

	_renderer->EndPass();

	// The overlay draws on top of the pass above, which is why it is not inside it
	if (const auto imguiLayer = _imguiLayer.lock()) [[likely]] {
		imguiLayer->Begin(deltaTime);

		for (const auto& layer: _layerStack)
			layer->OnRender();

		Events::AppRenderEvent renderEvent{};
		_dispatcher->DispatchAppRenderEvent(renderEvent);

		imguiLayer->End();
	}
}

void Application::_OnWindowClose(const Events::WindowCloseEvent& event) const {
	// Stop, not End: this runs inside a frame, and the loop has to finish it before unwinding. Start() calls End()
	// once Start() returns
	_runLoop->Stop();

	event.Consume();
}

void Application::_OnWindowResize(const Events::WindowResizeEvent&) const {
	// The window reports its first size while it is being built, which on some backends is before the renderer exists:
	// the view is laid out the moment it is installed, and that is a resize like any other. Nothing is lost by
	// ignoring it - the swapchain reads the window's size on its first frame anyway
	if (not _renderer)
		return;

	const auto [width, height] = _window->GetFrameSize();
	_renderer->OnResize(width, height);

	// A geometry change is also how a window arrives on a different screen, and the presentation pacing is measured
	// against that screen's refresh. Nothing else would notice: the configured rate has not changed, only what the
	// display can do with it
	_ApplyPresentPacing(_renderer->GetSwapchain().IsVSyncEnabled());
}

void Application::_OnVSyncChange(const Events::VSyncEvent& event) const {
	_runLoop->SetTargetFrameRate(_TargetFrameRate(event.GetState()));
	_ApplyPresentPacing(event.GetState());

	event.Consume();
}

void Application::_ApplyPresentPacing([[maybe_unused]] const bool vsync) const {
#if CE_RENDER_METAL
	if (_renderer->GetGraphicApi() != Types::GraphicsApi::Metal)
		return;

	auto& swapchain = static_cast<RHI::MetalSwapchain&>(_renderer->GetSwapchain());

	// With VSync on the acquire already blocks until the display is ready, so holding frames back on top of that
	// would only be a second pacer. Uncapped is a choice too: asking for no limit is asking to present the moment the
	// GPU is done, tearing included
	const auto configuredRate = Props().refreshRate;
	if (vsync or configuredRate == 0) {
		swapchain.SetMinimumPresentInterval(0.0_f32);
		return;
	}

	// The longer of the two intervals, and the display's is the half that matters: presenting more often than the
	// panel can scan is the definition of tearing, so a configured 240 on a 120 Hz screen has to become 120. Read
	// rather than remembered, and recomputed whenever the window reports a new geometry - which is what makes this
	// follow the window onto another monitor, and follow a refresh rate changed under it
	const auto displayRate = _window->GetRefreshRate();

	const auto configuredInterval = 1.0_f32 / static_cast<f32>(configuredRate);
	const auto displayInterval = displayRate != 0 ? 1.0_f32 / static_cast<f32>(displayRate) : 0.0_f32;

	swapchain.SetMinimumPresentInterval(std::max(configuredInterval, displayInterval));
#endif
}

u32 Application::_TargetFrameRate(const bool vsync) {
	// Zero - uncapped - is the right answer while VSync is on, and it is not a contradiction: the presentation call
	// already blocks until the display is ready, on every backend - whether it waits out a swap interval or waits for
	// a buffer to come free. Sleeping on top of that would mean two pacers, with the software one deciding - and the
	// software one samples the refresh rate once, so it goes on asking for the old rate after the window has been
	// dragged onto a slower display. Letting the display pace is what follows the window from screen to screen
	if (vsync)
		return 0;

	// Free-running: the only limit is the one the configuration asked for, and 0 there means genuinely uncapped
	return Props().refreshRate;
}

void Application::SetVSync(const bool enabled) const {
	_renderer->SetVSync(enabled);

	// Announced rather than applied here: the run loop's pacing, and any layer showing the frame rate, hang off this
	// channel. It is the one the render context used to fire, and it had no one left to fire it
	Events::VSyncEvent vsyncEvent{enabled};
	_dispatcher->DispatchRenderChangeVSyncEvent(vsyncEvent);
}

}
