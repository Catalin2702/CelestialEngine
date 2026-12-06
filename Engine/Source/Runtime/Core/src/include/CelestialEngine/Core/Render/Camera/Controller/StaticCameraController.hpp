//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Camera/Controller
// File: StaticCameraController.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_RENDER_CAMERA_CONTROLLER_STATICCAMERACONTROLLER_HPP
#define CE_CORE_RENDER_CAMERA_CONTROLLER_STATICCAMERACONTROLLER_HPP

#include "CelestialEngine/Core/Render/Camera/Controller/I_CameraController.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"


namespace CE::Core {

struct CameraControllerDescriptor;

class CE_CORE_API StaticCameraController final: public I_CameraController {
public:
	/**
	 * @brief A static controller has no settings
	 */
	explicit StaticCameraController(const CameraControllerDescriptor&);

	StaticCameraController(const StaticCameraController&) = delete;
	StaticCameraController(StaticCameraController&&) noexcept = default;

public:
	StaticCameraController& operator = (const StaticCameraController&) = delete;
	StaticCameraController& operator = (StaticCameraController&&) noexcept = default;

public:
	/**
	 * @brief Nothing to set up: the camera is never moved
	 */
	void OnAttach(Camera&) override;
	/**
	 * @brief Nothing to release
	 */
	void OnDetach() override;
	/**
	 * @brief Leaves the camera where it is
	 */
	void OnUpdate(Camera&, f32) override;
	/**
	 * @brief Reacts to nothing
	 * @return bool Always false
	 */
	bool OnEvent(Events::I_Event&) override { return false; }
	/**
	 * @brief Which controller this is
	 * @return Types::CameraController Static
	 */
	[[nodiscard]] Types::CameraController GetController() const override { return Types::CameraController::Static; }
};

}

#endif //CE_CORE_RENDER_CAMERA_CONTROLLER_STATICCAMERACONTROLLER_HPP
