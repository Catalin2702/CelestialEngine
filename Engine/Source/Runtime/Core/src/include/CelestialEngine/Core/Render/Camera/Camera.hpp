//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Camera
// File: Camera.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_RENDER_CAMERA_CAMERA_HPP
#define CE_CORE_RENDER_CAMERA_CAMERA_HPP

#include "CelestialEngine/Core/Render/Camera/Projection/I_CameraProjection.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"

#include "CelestialEngine/Types/Math/Glm.hpp"


namespace CE::Core {

struct CameraDescriptor;
struct CameraProjectionDescriptor;

class CE_CORE_API Camera {
public:
	/**
	 * @brief Builds the camera and its projection, and turns it to its look-at target when the descriptor has one
	 * @param cameraDescriptor Position, rotation and optional look-at target
	 * @param projectionDescriptor The projection to build
	 */
	Camera(const CameraDescriptor& cameraDescriptor, const CameraProjectionDescriptor& projectionDescriptor);

	Camera(const Camera&) = delete;
	Camera(Camera&& other) noexcept = default;

public:
	Camera& operator = (const Camera&) = delete;
	Camera& operator = (Camera&& other) noexcept = default;

public:
	/**
	 * @brief Replaces the projection with a new one
	 * @param descriptor The projection to build
	 */
	void SetProjection(const CameraProjectionDescriptor& descriptor);

	/**
	 * @brief Moves the camera
	 * @param position The new position, in world space
	 */
	void SetPosition(const glm::vec3& position) { _position = position; }
	/**
	 * @brief Turns the camera
	 * @param rotation The new rotation, normalised here
	 */
	void SetRotation(const glm::quat& rotation) { _rotation = glm::normalize(rotation); }
	/**
	 * @brief Turns the camera to face a point
	 * @param target The point to look at, in world space
	 * @param up The direction that stays up on screen
	 */
	void LookAt(const glm::vec3& target, const glm::vec3& up = {0.0, 1.0, 0.0});

public:
	/**
	 * @brief The projection, read-only
	 * @return const I_CameraProjection& The camera's projection
	 */
	[[nodiscard]] const I_CameraProjection& GetProjection() const { return *_projection; }
	/**
	 * @brief The projection, to change its viewport or clip planes
	 * @return I_CameraProjection& The camera's projection
	 */
	[[nodiscard]] I_CameraProjection& GetProjection() { return *_projection; }

	/**
	 * @brief The position
	 * @return const glm::vec3& The position, in world space
	 */
	[[nodiscard]] const glm::vec3& GetPosition() const { return _position; }
	/**
	 * @brief The rotation
	 * @return const glm::quat& The rotation, normalised
	 */
	[[nodiscard]] const glm::quat& GetRotation() const { return _rotation; }

	/**
	 * @brief The direction the camera faces
	 * @return glm::vec3 The world forward axis, rotated
	 */
	[[nodiscard]] glm::vec3 GetForward() const { return _rotation * CE_WORLD_FORWARD; }
	/**
	 * @brief The camera's right
	 * @return glm::vec3 The world right axis, rotated
	 */
	[[nodiscard]] glm::vec3 GetRight() const { return _rotation * CE_WORLD_RIGHT; }
	/**
	 * @brief The camera's up
	 * @return glm::vec3 The world up axis, rotated
	 */
	[[nodiscard]] glm::vec3 GetUp() const { return _rotation * CE_WORLD_UP; }

private:
	std::shared_ptr<I_CameraProjection> _projection;

	glm::vec3 _position;
	glm::quat _rotation;
};

}

#endif //CE_CORE_RENDER_CAMERA_CAMERA_HPP
