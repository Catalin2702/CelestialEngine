//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Camera
// File: CameraRig.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-08
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_RENDER_CAMERA_CAMERARIG_HPP
#define CE_CORE_RENDER_CAMERA_CAMERARIG_HPP

#include "CelestialEngine/Core/Render/Camera/Camera.hpp"
#include "CelestialEngine/Core/Render/Camera/Controller/I_CameraController.hpp"

#include <memory>


namespace CE::Core {

class CameraRig {
public:
	/**
	 * @brief Builds the camera and attaches the controller to it
	 * @param cameraDescriptor The camera's position and rotation
	 * @param cameraProjectionDescriptor Its projection
	 * @param cameraControllerDescriptor The controller that moves it
	 */
	CameraRig(const CameraDescriptor& cameraDescriptor,
		const CameraProjectionDescriptor& cameraProjectionDescriptor,
		const CameraControllerDescriptor& cameraControllerDescriptor);

	CameraRig(const CameraRig&) = delete;
	CameraRig(CameraRig&&) noexcept = default;

public:
	CameraRig& operator = (const CameraRig&) = delete;
	CameraRig& operator = (CameraRig&&) noexcept = default;

public:
	/**
	 * @brief Lets the controller move the camera
	 * @param deltaTime The seconds since the previous frame
	 */
	void OnUpdate(f32 deltaTime);
	/**
	 * @brief Offers an event to the controller
	 * @param event The event
	 * @return bool True when the controller acted on it
	 */
	[[nodiscard]] bool OnEvent(Events::I_Event& event) const;

public:
	/**
	 * @brief Replaces the camera's projection, detaching the controller around the change
	 * @param descriptor The projection to build
	 */
	void SetProjection(const CameraProjectionDescriptor& descriptor);
	/**
	 * @brief Replaces the controller: the old one detaches, the new one attaches to the camera
	 * @param descriptor The controller to build
	 */
	void SetController(const CameraControllerDescriptor& descriptor);

public:
	/**
	 * @brief The matrices the renderer draws with
	 * @return Types::CameraData View, projection, their product and the camera position
	 */
	[[nodiscard]] Types::CameraData GetCameraData() const;
	/**
	 * @brief The camera, read-only
	 * @return const Camera& The rig's camera
	 */
	[[nodiscard]] const Camera& GetCamera() const { return _camera; }
	/**
	 * @brief The camera
	 * @return Camera& The rig's camera
	 */
	[[nodiscard]] Camera& GetCamera() { return _camera; }

private:
	Camera _camera;
	std::unique_ptr<I_CameraController> _cameraController;
};

}

#endif //CE_CORE_RENDER_CAMERA_CAMERARIG_HPP
