//
// Module: CelestialEngine/Engine/Source/Runtime/Layers
// File: LayerStack.hpp
// Created by: Catalin Chirosca
// Created: 2026-02-19
// Updated by: Catalin Chirosca
// Updated: 2026-12-08
//

#pragma once

#ifndef CE_CORE_LAYERS_LAYERSTACK_HPP
#define CE_CORE_LAYERS_LAYERSTACK_HPP

#include <CelestialEngine/Define/DynamicLinker.hpp>

#include <memory>
#include <vector>


namespace CE::Core {

class I_Layer;

/**
 * @class LayerStack
 * @brief Container for managing application layers and overlays
 * @details Maintains an ordered collection of layers where regular layers are inserted
 *			before overlays. Layers are updated/rendered in order, while events propagate
 *			in reverse order (overlays receive events first). This allows overlays like
 *			UI or debug tools to intercept events before they reach game layers
 */
class CE_CORE_API LayerStack {
public:
	using StackContainer = std::vector<std::shared_ptr<I_Layer>>;

public:
	/**
	 * @brief Constructor
	 * @details Initializes an empty layer stack
	 */
	LayerStack();

	/**
	 * @brief Destructor
	 * @details Cleans up all layers in the stack
	 */
	~LayerStack();

public:
	/**
	 * @brief Adds a layer to the stack
	 * @param layer Pointer to the layer to add
	 * @details Layers are inserted before overlays in the stack. The layer's
	 *			OnAttach() method is called after insertion
	 */
	void PushLayer(const std::shared_ptr<I_Layer>& layer);

	/**
	 * @brief Adds an overlay to the stack
	 * @param overlay Pointer to the overlay layer to add
	 * @details Overlays are always inserted at the end of the stack, after all
	 *			regular layers. The overlay's OnAttach() method is called after insertion
	 */
	void PushOverlay(const std::shared_ptr<I_Layer>& overlay);

	/**
	 * @brief Removes a layer from the stack
	 * @param layer Pointer to the layer to remove
	 * @details The layer's OnDetach() method is called before removal
	 */
	void PopLayer(const std::shared_ptr<I_Layer>& layer);

	/**
	 * @brief Removes an overlay from the stack
	 * @param overlay Pointer to the overlay to remove
	 * @details The overlay's OnDetach() method is called before removal
	 */
	void PopOverlay(const std::shared_ptr<I_Layer>& overlay);

	/**
	 * @brief Replace a layer (or overlay) with a new one
	 * @param oldLayer Pointer to the old layer to replace
	 * @param newLayer Pointer to the new layer that replace the old one
	 * @details The old layer's OnDetach() and new layer's OnAttach() methods are called
	 */
	void ReplaceLayer(const std::shared_ptr<I_Layer>& oldLayer, const std::shared_ptr<I_Layer>& newLayer);

	/**
	 * @brief Clears all layers from the stack
	 * @details Detaches and deletes all layers. This is useful for explicit cleanup
	 *			before the window and the device a layer may still be holding are destroyed
	 */
	void Clear();

public:
	/**
	 * @brief Checks if the layer stack is empty
	 * @return bool True if the stack has no layers, false otherwise
	 */
	[[nodiscard]] bool Empty() const { return _layers.empty(); }

	/**
	 * @brief Gets the number of layers in the stack
	 * @return std::size_t The number of layers currently in the stack
	 */
	[[nodiscard]] std::size_t Size() const { return _layers.size(); }

	/**
	 * @brief Gets an iterator to the beginning of the layer stack
	 * @return StackContainer::iterator Iterator pointing to the first layer
	 */
	StackContainer::iterator begin() { return _layers.begin(); }

	/**
	 * @brief Gets an iterator to the end of the layer stack
	 * @return StackContainer::iterator Iterator pointing past the last layer
	 */
	StackContainer::iterator end() { return _layers.end(); }

private:
	StackContainer _layers;       ///< Vector containing all layers and overlays
	unsigned int _lastLayerIndex = 0;      ///< Iterator marking the position to insert layers (before overlays)
};

}

#endif //CE_CORE_LAYERS_LAYERSTACK_HPP
