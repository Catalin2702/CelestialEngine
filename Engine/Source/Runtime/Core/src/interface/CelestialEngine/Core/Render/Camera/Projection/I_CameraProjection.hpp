//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Camera/Projection
// File: I_CameraProjection.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_RENDER_CAMERA_PROJECTION_I_CAMERAPROJECTION_HPP
#define CE_CORE_RENDER_CAMERA_PROJECTION_I_CAMERAPROJECTION_HPP

#include "CelestialEngine/Types/Types.hpp"

#include "CelestialEngine/Types/Math/Glm.hpp"

#include <memory>


namespace CE::Core {

struct CameraProjectionDescriptor;

class I_CameraProjection {
public:
	virtual ~I_CameraProjection() = default;

public:
	/**
	 * @brief Creates the projection the descriptor names
	 * @param descriptor The projection's type and settings
	 * @return std::unique_ptr<I_CameraProjection> The projection
	 */
	[[nodiscard]] static std::unique_ptr<I_CameraProjection> MakeCameraProjection(const CameraProjectionDescriptor& descriptor);

public:
	/**
	 * @brief Sets the viewport the aspect ratio comes from
	 * @param width The viewport width, in pixels
	 * @param height The viewport height, in pixels
	 */
	virtual void SetViewportSize(u32 width, u32 height) = 0;
	/**
	 * @brief Sets the near plane
	 * @param nearClip The distance of the near plane
	 */
	virtual void SetNearClip(f32 nearClip) = 0;
	/**
	 * @brief Sets the far plane
	 * @param farClip The distance of the far plane
	 */
	virtual void SetFarClip(f32 farClip) = 0;
	/**
	 * @brief Sets the depth range clip space maps onto, which the backend decides
	 * @param convention The backend's clip convention
	 */
	virtual void SetClipConvention(Types::ClipConvention convention) = 0;

public:
	/**
	 * @brief Which projection this is
	 * @return Types::CameraProjection Its kind
	 */
	[[nodiscard]] virtual Types::CameraProjection GetProjection() const = 0;
	/**
	 * @brief The projection matrix
	 * @return const glm::mat4& The matrix for the current settings
	 */
	[[nodiscard]] virtual const glm::mat4& GetProjectionMatrix() const = 0;
	/**
	 * @brief The viewport's width over its height
	 * @return f32 The aspect ratio
	 */
	[[nodiscard]] virtual f32 GetAspectRatio() const = 0;
	/**
	 * @brief The near plane
	 * @return f32 Its distance
	 */
	[[nodiscard]] virtual f32 GetNearClip() const = 0;
	/**
	 * @brief The far plane
	 * @return f32 Its distance
	 */
	[[nodiscard]] virtual f32 GetFarClip() const = 0;
};

}

#endif //CE_CORE_RENDER_CAMERA_PROJECTION_I_CAMERAPROJECTION_HPP
