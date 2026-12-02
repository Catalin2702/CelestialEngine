//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Layers/ImGui/Platforms/Mac/Metal
// File: ImGuiMetalLayer.cpp
// Created by: Catalin Chirosca
// Created: 2026-03-17
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/Core/Layers/ImGui/Platforms/Mac/Metal/ImGuiMetalLayer.hpp"

#include "CelestialEngine/Core/Layers/ImGui/Platforms/Mac/Metal/ImGuiMetalBridge.h"
#include "CelestialEngine/Core/Core.hpp"
#include "CelestialEngine/Events/Events.hpp"
#include "CelestialEngine/IO/FileSystem/FileSystem.hpp"
#include "CelestialEngine/RHI/Conversion/Platforms/Mac/Metal/MetalConversion.hpp"
#include "CelestialEngine/RHI/Device/Platforms/Mac/Metal/MetalGraphicDevice.hpp"
#include "CelestialEngine/RHI/Swapchain/Platforms/Mac/Metal/MetalSwapchain.hpp"
#include "CelestialEngine/RHI/Texture/Platforms/Mac/Metal/MetalTexture.hpp"
#include "CelestialEngine/Types/Build/Build.hpp"
#include "CelestialEngine/Core/Config/Config.hpp"
#include "CelestialEngine/Core/Layers/ImGui/ImGuiHelpers.hpp"

#include <Metal/Metal.hpp>

#include <imgui.h>


namespace CE::Core {

ImGuiMetalLayer::ImGuiMetalLayer(): I_ImGuiLayer("ImGuiMetalLayer"), _window(std::nullopt) {
}

ImGuiMetalLayer::~ImGuiMetalLayer() {
	// Explicit, though _subscriptions would release itself a moment later anyway: the dispatchers must stop being able
	// to call back into this layer before _Shutdown starts tearing its ImGui context down.
	ImGuiMetalLayer::UnsubscribeFromEventHub();

	// Ensure _Shutdown is called if OnDetach was not called
	ImGuiMetalLayer::_Shutdown();
}

void ImGuiMetalLayer::OnRender() const {
	if (not _currentFrameStarted) [[unlikely]]
		return;

	const auto windowProps = Core::Config::GetWindowProps();

	ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
	ImGui::SetNextWindowPos(ImVec2(50, 50), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(400, 300), ImGuiCond_FirstUseEver);
	ImGui::Begin("Test Window");
	Core::ImguiText("W-API: {}", windowProps.windowApi);
	Core::ImguiText("G-API: {}", windowProps.graphicsApi);
	Core::ImguiText("Build: {}", Types::GetCurrentBuildTypeString().c_str());
	Core::ImguiText("FPS: {:.1f}", ImGui::GetIO().Framerate);
	Core::ImguiText("Delta: {:.5f} s", _deltaTime);
	ImGui::End();

	static bool show = true;
	ImGui::ShowDemoWindow(&show);
}

void ImGuiMetalLayer::SubscribeToEventHub(I_EventHubDispatcher& eventHubDispatcher) {
	UnsubscribeFromEventHub();

	// Named concretely: the Metal-only view-resize channel lives on the derived type, not on the interface. The hub
	// arrives as a parameter, so the layer no longer has to know which application owns it.
	auto* const hub = dynamic_cast<CocoaEventHubDispatcher*>(&eventHubDispatcher);
	if (not hub) [[unlikely]] {
		constexpr auto error = "ImGuiMetalLayer::SubscribeToEventHub: the Metal ImGui layer needs a Cocoa event hub!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	_subscriptions[MouseMoved] = hub->mouseEventHub.onMovedMulticastDispatcher.SubscribeScoped(EventDelegate<Events::MouseMovedEvent&>::FromConstMethod<ImGuiMetalLayer, &ImGuiMetalLayer::_OnMouseMoved>(this));
	_subscriptions[MouseDragged] = hub->mouseEventHub.onDraggedMulticastDispatcher.SubscribeScoped(EventDelegate<Events::MouseDraggedEvent&>::FromConstMethod<ImGuiMetalLayer, &ImGuiMetalLayer::_OnMouseDragged>(this));
	_subscriptions[MouseWheelScrolled] = hub->mouseEventHub.onWheelScrolledMulticastDispatcher.SubscribeScoped(EventDelegate<Events::MouseWheelScrolledEvent&>::FromConstMethod<ImGuiMetalLayer, &ImGuiMetalLayer::_OnMouseScrolled>(this));
	_subscriptions[MouseButtonPressed] = hub->mouseEventHub.onButtonPressedMulticastDispatcher.SubscribeScoped(EventDelegate<Events::MouseButtonPressedEvent&>::FromConstMethod<ImGuiMetalLayer, &ImGuiMetalLayer::_OnMouseButtonPressed>(this));
	_subscriptions[MouseButtonRelease] = hub->mouseEventHub.onButtonReleasedMulticastDispatcher.SubscribeScoped(EventDelegate<Events::MouseButtonReleasedEvent&>::FromConstMethod<ImGuiMetalLayer, &ImGuiMetalLayer::_OnMouseButtonReleased>(this));
	_subscriptions[KeyboardKeyPressed] = hub->keyboardEventHub.onPressedMulticastDispatcher.SubscribeScoped(EventDelegate<Events::KeyPressedEvent&>::FromConstMethod<ImGuiMetalLayer, &ImGuiMetalLayer::_OnKeyPressed>(this));
	_subscriptions[KeyboardKeyReleased] = hub->keyboardEventHub.onReleasedMulticastDispatcher.SubscribeScoped(EventDelegate<Events::KeyReleasedEvent&>::FromConstMethod<ImGuiMetalLayer, &ImGuiMetalLayer::_OnKeyReleased>(this));
	_subscriptions[KeyboardCharTyped] = hub->keyboardEventHub.onTypedMulticastDispatcher.SubscribeScoped(EventDelegate<Events::KeyTypedEvent&>::FromConstMethod<ImGuiMetalLayer, &ImGuiMetalLayer::_OnKeyTyped>(this));
	_subscriptions[ViewResize] = hub->renderEventHub.onResizeViewDispatcher.SubscribeScoped(EventDelegate<Events::ViewResizeEvent&>::FromConstMethod<ImGuiMetalLayer, &ImGuiMetalLayer::_OnViewResized>(this));
}

void ImGuiMetalLayer::UnsubscribeFromEventHub() {
	// Assigning an empty array over the live one runs every token's Reset: no hub to reach for, and nothing to keep
	// in step with the enum by hand.
	_subscriptions = {};
}

void ImGuiMetalLayer::Begin(const f32 deltaTime) {
	_currentFrameStarted = false;
	_deltaTime = deltaTime;

	// The scene target, not the drawable. The overlay is a second pass over what the renderer has already drawn, and
	// that image lives in a texture of ours until the composite pass copies it into the back buffer. Opening this on
	// the drawable is what used to leave the scene's stored image in the buffer the display was scanning - visible,
	// above about 240 fps with display sync off, as a band of the previous pass across the top of the window.
	const auto* const sceneColor = Application::Get().GetRenderer().GetSceneColorTarget();
	if (not sceneColor) [[unlikely]] {
		// No target means the renderer skipped this frame; the overlay skips it too, and says nothing - the renderer
		// has already reported it once.
		return;
	}

	_frameContext.sceneTexture = _PlainSceneView(static_cast<const RHI::MetalTexture*>(sceneColor)->GetTexture());

	// The frame's buffer, shared with the renderer's passes rather than one of our own: the overlay is another pass of
	// the same frame, and Metal only orders a pass that loads against a pass that wrote within one command buffer.
	_frameContext.commandBuffer = _graphicDevice->GetFrameCommandBuffer();

	const auto renderPassDescriptor = NS::RetainPtr(MTL::RenderPassDescriptor::renderPassDescriptor());

	auto* const colorAttachment = renderPassDescriptor->colorAttachments()->object(0);
	colorAttachment->setTexture(_frameContext.sceneTexture);

	// Load, never clear: this is a second pass over a target the scene has already been drawn into.
	colorAttachment->setLoadAction(MTL::LoadActionLoad);
	colorAttachment->setStoreAction(MTL::StoreActionStore);

	_frameContext.renderCommandEncoder = _frameContext.commandBuffer->renderCommandEncoder(renderPassDescriptor.get());

	ImGuiMetalNewFrame(renderPassDescriptor.get());

	ImGui::GetIO().DeltaTime = _deltaTime > 0.0f ? _deltaTime : 1.0f / 60.0f;

	ImGui::NewFrame();
	_currentFrameStarted = true;
}

void ImGuiMetalLayer::End() {
	if (not _currentFrameStarted) [[unlikely]]
		return;

	ImGui::Render();
	ImGuiMetalRenderDrawData(ImGui::GetDrawData(), _frameContext.commandBuffer, _frameContext.renderCommandEncoder);

	_frameContext.renderCommandEncoder->endEncoding();

	// Neither presented nor committed: the buffer is the frame's, and the swapchain commits it with the present once
	// every pass has closed.
	_frameContext.commandBuffer = nullptr;
}

void ImGuiMetalLayer::_Init() {
	IMGUI_CHECKVERSION();

	try {
		auto* const context = ImGui::CreateContext();
		ImGui::SetCurrentContext(context);
		ImGui::StyleColorsDark();

		auto& io = ImGui::GetIO();

		// The layout is the user's, so it lives in the writable per-user mount. Without that mount the path is empty
		// and saving is turned off, rather than ImGui writing next to the executable.
		Core::SetImGuiIniFile(io, IO::FileSystem::ToNativePath("config://imgui.ini").value_or(std::filesystem::path{}));

		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

		auto& app = Application::Get();

		const auto* const window = dynamic_cast<const CocoaWindow*>(&app.GetWindow());
		if (not window) [[unlikely]] {
			constexpr auto error = "ImGuiMetalLayer::_Init: the Metal ImGui layer needs a Cocoa window!";
			CE_CORE_ERROR(error);
			throw std::runtime_error(error);
		}
		_window = *window;

		// Checked, not asserted, and once: the renderer is built before any layer is attached, but a mismatched pair
		// would otherwise show up as a crash inside the ImGui backend rather than as a sentence.
		auto& renderer = app.GetRenderer();
		if (renderer.GetGraphicApi() != Types::GraphicsApi::Metal) [[unlikely]] {
			constexpr auto error = "ImGuiMetalLayer::_Init: the Metal ImGui layer needs a Metal renderer!";
			CE_CORE_ERROR(error);
			throw std::runtime_error(error);
		}

		_graphicDevice = &static_cast<RHI::MetalGraphicDevice&>(renderer.GetGraphicDevice());
		_swapchain = &static_cast<RHI::MetalSwapchain&>(renderer.GetSwapchain());

		// The backend builds its font atlas and its buffer pool on this device, and never touches the engine's RHI -
		// which is why ImGui needs no I_Texture and no 16-bit index buffer to run here.
		ImGuiMetalInit(_graphicDevice->GetDevice());

		const auto [width, height] = _window->get().GetFrameSize();
		const auto scale = _window->get().GetContentScale();
		const auto safeScale = scale > 0.0f ? scale : 1.0f;

		// Points, with the scale declared separately - the same pair _OnViewResized computes. Setting pixels here and
		// points there left the two disagreeing by the content scale until the first resize arrived, and ImGui derives
		// its render target size from DisplaySize * DisplayFramebufferScale: twice the drawable, so every scissor
		// rectangle landed off the part of the buffer that is actually shown.
		io.DisplaySize = ImVec2(static_cast<f32>(width) / safeScale, static_cast<f32>(height) / safeScale);
		io.DisplayFramebufferScale = ImVec2(safeScale, safeScale);

		_initialized = true;
	}
	catch (...) {
		_initialized = false;
		throw;
	}
}

void ImGuiMetalLayer::_Shutdown() {
	if (not _initialized) [[unlikely]]
		return;
	_initialized = false;

	ImGuiMetalShutdown();
	ImGui::DestroyContext();
}

void ImGuiMetalLayer::_OnMouseMoved(Events::MouseMovedEvent& event) const {
	// Captured, the pointer belongs to the camera: the virtual position must not hover or click an invisible UI.
	if (Input::IsCursorCaptured())
		return;

	auto& io = ImGui::GetIO();
	io.AddMousePosEvent(event.GetX(), event.GetY());
}

void ImGuiMetalLayer::_OnMouseDragged(Events::MouseDraggedEvent& event) const {
	// Captured, the pointer belongs to the camera: the virtual position must not hover or click an invisible UI.
	if (Input::IsCursorCaptured())
		return;

	auto& io = ImGui::GetIO();
	io.AddMousePosEvent(event.GetX(), event.GetY());
}

void ImGuiMetalLayer::_OnMouseScrolled(Events::MouseWheelScrolledEvent& event) const {
	// Captured, the pointer belongs to the camera: the virtual position must not hover or click an invisible UI.
	if (Input::IsCursorCaptured())
		return;

	auto& io = ImGui::GetIO();
	io.AddMouseWheelEvent(event.GetXOffset(), event.GetYOffset());
}

void ImGuiMetalLayer::_OnMouseButtonPressed(Events::MouseButtonPressedEvent& event) const {
	// Captured, the pointer belongs to the camera: the virtual position must not hover or click an invisible UI.
	if (Input::IsCursorCaptured())
		return;

	const auto button = Core::ImGuiKeyFromMouseButton(event.GetMouseButton());
	if (button >= ImGuiMouseButton_COUNT) [[unlikely]]
		return;

	ImGui::GetIO().AddMouseButtonEvent(button, true);
}

void ImGuiMetalLayer::_OnMouseButtonReleased(Events::MouseButtonReleasedEvent& event) const {
	const auto button = Core::ImGuiKeyFromMouseButton(event.GetMouseButton());
	if (button >= ImGuiMouseButton_COUNT) [[unlikely]]
		return;

	ImGui::GetIO().AddMouseButtonEvent(button, false);
}

void ImGuiMetalLayer::_OnKeyPressed(Events::KeyPressedEvent& event) const {
	const auto key = Core::ImGuiKeyFromKeyboard(event.GetKeyCode());
	if (key == ImGuiKey_None) [[unlikely]]
		return;

	ImGui::GetIO().AddKeyEvent(key, true);
}

void ImGuiMetalLayer::_OnKeyReleased(Events::KeyReleasedEvent& event) const {
	const auto key = Core::ImGuiKeyFromKeyboard(event.GetKeyCode());
	if (key == ImGuiKey_None) [[unlikely]]
		return;

	ImGui::GetIO().AddKeyEvent(key, false);
}

void ImGuiMetalLayer::_OnKeyTyped(Events::KeyTypedEvent& event) const {
	const unsigned int codepoint = event.GetKeyCode();
	if (codepoint == 0) [[unlikely]]
		return;

	ImGui::GetIO().AddInputCharacter(codepoint);
}

void ImGuiMetalLayer::_OnViewResized(Events::WindowResizeEvent& event) const {
	auto& io = ImGui::GetIO();

	// The event reports the resize in backing pixels (the drawable size). ImGui expects DisplaySize in logical points and
	// applies DisplayFramebufferScale on top, so feeding pixels here would f64-count the scale and render the UI zoomed in
	// with its right/bottom pushed off the drawable. Convert back to points.
	const auto scale = _window ? _window->get().GetContentScale() : 1.0f;
	const auto safeScale = scale > 0.0f ? scale : 1.0f;

	io.DisplaySize = ImVec2(static_cast<f32>(event.GetWidth()) / safeScale, static_cast<f32>(event.GetHeight()) / safeScale);
	io.DisplayFramebufferScale = ImVec2(safeScale, safeScale);
}
MTL::Texture* ImGuiMetalLayer::_PlainSceneView(MTL::Texture* sceneTexture) {
	const auto plainFormat = RHI::ToMetal(Types::WithoutSrgb(RHI::FromMetal(sceneTexture->pixelFormat())));

	// A target that is not sRGB needs no view: ImGui can draw into it as it is.
	if (plainFormat == sceneTexture->pixelFormat())
		return sceneTexture;

	// Once per target, not per frame: the renderer keeps the same texture until the window is resized.
	if (sceneTexture != _plainSceneViewSource) {
		_plainSceneView = NS::TransferPtr(sceneTexture->newTextureView(plainFormat));
		_plainSceneViewSource = sceneTexture;
	}

	return _plainSceneView.get();
}

}
