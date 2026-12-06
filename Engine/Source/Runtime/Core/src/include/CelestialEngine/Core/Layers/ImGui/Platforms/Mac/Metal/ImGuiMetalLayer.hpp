//
// Module: CelestialEngine/Engine/Source/Runtime/Layers/ImGui/Platforms/Mac/Metal
// File: ImGuiMetalLayer.hpp
// Created by: Catalin Chirosca
// Created: 2026-03-17
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_LAYERS_IMGUIMETALLAYER_HPP
#define CE_CORE_LAYERS_IMGUIMETALLAYER_HPP

#include "CelestialEngine/Core/Layers/ImGui/I_ImGuiLayer.hpp"

#include "CelestialEngine/Core/Window/Platforms/Mac/Cocoa/CocoaWindow.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Var/Vars.hpp"

#include <array>
#include <functional>
#include <optional>


namespace CA {
class MetalLayer;
}

namespace MTL {
class CommandBuffer;
class RenderCommandEncoder;
class Texture;
}

namespace CE::Events {
class MouseDraggedEvent;
}

namespace CE::RHI {
class MetalGraphicDevice;
class MetalSwapchain;
}

namespace CE::Core {

class CocoaEventHubDispatcher;

class CE_CORE_API ImGuiMetalLayer final: public I_ImGuiLayer {
	enum EventHubSubscription: u8 {
		MouseMoved = 0,
		MouseDragged,
		MouseWheelScrolled,
		MouseButtonPressed,
		MouseButtonRelease,
		KeyboardKeyPressed,
		KeyboardKeyReleased,
		KeyboardCharTyped,
		ViewResize,
		_Count
	};

	struct MetalFrameContext {
		/// The scene target seen without the sRGB curve (see _PlainSceneView): what the overlay's pass draws into
		MTL::Texture* sceneTexture = nullptr;
		/// Borrowed from the device: it is the frame's buffer, shared with every other pass
		MTL::CommandBuffer* commandBuffer = nullptr;
		MTL::RenderCommandEncoder* renderCommandEncoder = nullptr;  ///< Pointer to the Metal render command encoder
	};

public:
	/**
	 * @brief Default constructor
	 */
	ImGuiMetalLayer();

	/**
	 * @brief Shuts the ImGui Metal and macOS backends down
	 */
	~ImGuiMetalLayer() override;

public:
	/**
	 * @brief Renders the layer's ImGui widgets (called between Begin and End)
	 */
	void OnRender() const override;

	/**
	 * @brief Starts a new ImGui frame on the Metal backend
	 * @param deltaTime Time elapsed since the previous frame, fed to the ImGui IO
	 */
	void Begin(f32 deltaTime) override;

	/**
	 * @brief Finalizes the ImGui frame and encodes its draw data into the current Metal render pass
	 */
	void End() override;

public:
	/**
	 * @brief Subscribes this layer's input handlers to the Cocoa event hub
	 * @param eventHubDispatcher The hub to subscribe to, which must be the Cocoa one - the view-resize channel this
	 *			layer needs exists only on that backend
	 * @details Input is delivered directly from the hub (no layer-stack traversal): each ImGui handler becomes a hub
	 *			subscriber. Call UnsubscribeFromEventHub before the layer is destroyed to avoid dangling delegates
	 */
	void SubscribeToEventHub(I_EventHubDispatcher& eventHubDispatcher) override;

	/**
	 * @brief Releases this layer's subscriptions, which is all it takes to leave the hub
	 */
	void UnsubscribeFromEventHub() override;

protected:
	/**
	 * @brief Initializes the ImGui context and its Metal/OSX backends
	 */
	void _Init() override;

	/**
	 * @brief Shuts down the ImGui backends and destroys the context
	 */
	void _Shutdown() override;

	/**
	 * @brief Feeds the cursor position to ImGui
	 */
	void _OnMouseMoved(Events::MouseMovedEvent& event) const override;

	/**
	 * @brief Feeds the cursor position to ImGui during a drag
	 */
	void _OnMouseDragged(Events::MouseDraggedEvent& event) const override;

	/**
	 * @brief Feeds the scroll wheel offsets to ImGui
	 */
	void _OnMouseScrolled(Events::MouseWheelScrolledEvent& event) const override;

	/**
	 * @brief Feeds the button press to ImGui and consumes the event when ImGui wants the mouse
	 */
	void _OnMouseButtonPressed(Events::MouseButtonPressedEvent& event) const override;

	/**
	 * @brief Feeds the button release to ImGui
	 */
	void _OnMouseButtonReleased(Events::MouseButtonReleasedEvent& event) const override;

	/**
	 * @brief Feeds the key press to ImGui and consumes the event when ImGui wants the keyboard
	 */
	void _OnKeyPressed(Events::KeyPressedEvent& event) const override;

	/**
	 * @brief Feeds the key release to ImGui
	 */
	void _OnKeyReleased(Events::KeyReleasedEvent& event) const override;

	/**
	 * @brief Feeds the typed character to ImGui text input
	 */
	void _OnKeyTyped(Events::KeyTypedEvent& event) const override;

	/**
	 * @brief Updates ImGui's display size on view resize
	 */
	void _OnViewResized(Events::WindowResizeEvent& event) const override;

private:
	/**
	 * @brief Gets the scene target as a texture of its plain twin format, the one the overlay draws into
	 * @details ImGui's colours are sRGB values, blended as they are. Drawn into the sRGB scene target directly they
	 *			would be encoded once more on write and come out washed out; through a BGRA8Unorm view of the same
	 *			memory they land as the bytes ImGui meant, and the composite's decode and re-encode give them back
	 *			unchanged. The view is a second way of reading the same texels, not a copy
	 */
	[[nodiscard]] MTL::Texture* _PlainSceneView(MTL::Texture* sceneTexture);

private:
	/// The two halves of what used to be MetalContext: the device the ImGui backend allocates its font atlas and its
	/// buffers on, and the swapchain that owns this frame's drawable. Borrowed - the renderer owns both, and it
	/// outlives every layer
	RHI::MetalGraphicDevice* _graphicDevice = nullptr;
	RHI::MetalSwapchain* _swapchain = nullptr;

	std::optional<std::reference_wrapper<const CocoaWindow>> _window; ///< Cached Cocoa window for the display size
	MetalFrameContext _frameContext;    ///< Cached frame context for the current frame

	/// The plain-format view of the scene target and the texture it was made from, remade when the renderer replaces
	/// the target (a resize). Owned: a view keeps its texture alive, and this one is dropped with the layer
	NS::SharedPtr<MTL::Texture> _plainSceneView;
	const MTL::Texture* _plainSceneViewSource = nullptr;

	/// Owning tokens, ordered to match the enum above. The hub itself is not kept: each token already knows the
	/// dispatcher it came from, so releasing the array is the whole of unsubscribing - including when the array is
	/// released by ~ImGuiMetalLayer rather than by anybody calling
	std::array<Subscription, _Count> _subscriptions;
};

}

#endif //CE_CORE_LAYERS_IMGUIMETALLAYER_HPP
