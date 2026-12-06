//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Camera/Controller
// File: I_CameraController.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_RENDER_CAMERA_CONTROLLER_I_CAMERACONTROLLER_HPP
#define CE_CORE_RENDER_CAMERA_CONTROLLER_I_CAMERACONTROLLER_HPP

#include "CelestialEngine/Types/Types.hpp"

#include <memory>

namespace CE::Events {
class I_Event;
}

namespace CE::Core {

struct CameraControllerDescriptor;
class Camera;

class I_CameraController {
public:
	virtual ~I_CameraController() = default;

public:
	/**
	 * @brief Creates the controller the descriptor names
	 * @param descriptor A static or free controller descriptor
	 * @return std::unique_ptr<I_CameraController> The controller, not attached yet
	 */
	[[nodiscard]] static std::unique_ptr<I_CameraController> MakeCameraController(const CameraControllerDescriptor& descriptor);

public:
	/**
	 * @brief Called when the controller starts driving a camera
	 * @param camera The camera to drive
	 */
	virtual void OnAttach(Camera& camera) = 0;
	/**
	 * @brief Called when the controller stops driving its camera: releases what it took (a captured cursor)
	 */
	virtual void OnDetach() = 0;
	/**
	 * @brief Moves the camera for one frame
	 * @param camera The camera to move
	 * @param deltaTime The seconds since the previous frame
	 */
	virtual void OnUpdate(Camera& camera, f32 deltaTime) = 0;
	/**
	 * @brief Offers an event to the controller
	 * @param event The event
	 * @return bool True when the controller acted on it, so the caller consumes it
	 */
	virtual bool OnEvent(Events::I_Event& event) = 0;

public:
	/**
	 * @brief Which controller this is
	 * @return Types::CameraController Its kind
	 */
	[[nodiscard]] virtual Types::CameraController GetController() const = 0;
};

}

#endif //CE_CORE_RENDER_CAMERA_CONTROLLER_I_CAMERACONTROLLER_HPP
