//
// Module: CelestialEngine/Engine/Source/Runtime/Core/Render/Camera/Projection
// File: OrthographicCameraProjection.hpp
// Created by: Catalin Chirosca
// Created: 2026-09-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_CORE_RENDER_CAMERA_PROJECTION_ORTHOGRAPHICCAMERAPROJECTION_HPP
#define CE_CORE_RENDER_CAMERA_PROJECTION_ORTHOGRAPHICCAMERAPROJECTION_HPP

#include "CelestialEngine/Core/Render/Camera/Projection/I_CameraProjection.hpp"


namespace CE::Core {

class CE_CORE_API OrthographicCameraProjection final: public I_CameraProjection {
public:
	/**
	 * @brief Keeps the descriptor's size, viewport, clip planes and convention; the matrix is built on first use
	 * @param descriptor The projection's settings
	 */
	explicit OrthographicCameraProjection(const CameraProjectionDescriptor& descriptor);

	OrthographicCameraProjection(const OrthographicCameraProjection&) = delete;
	OrthographicCameraProjection(OrthographicCameraProjection&&) noexcept = default;

public:
	/**
	 * @brief Sets the viewport the aspect ratio comes from; the matrix is rebuilt on next use
	 * @param width The viewport width, in pixels
	 * @param height The viewport height, in pixels
	 */
	void SetViewportSize(const u32 width, const u32 height) override {
		_width = width;
		_height = height;
		_dirty = true;
	}
	/**
	 * @brief Sets the near plane; the matrix is rebuilt on next use
	 * @param nearClip The distance of the near plane
	 */
	void SetNearClip(const f32 nearClip) override {
		_nearClip = nearClip;
		_dirty = true;
	}
	/**
	 * @brief Sets the far plane; the matrix is rebuilt on next use
	 * @param farClip The distance of the far plane
	 */
	void SetFarClip(const f32 farClip) override {
		_farClip = farClip;
		_dirty = true;
	}
	/**
	 * @brief Sets the depth range clip space maps onto; the matrix is rebuilt on next use
	 * @param convention The backend's clip convention
	 */
	void SetClipConvention(const Types::ClipConvention convention) override {
		_convention = convention;
		_dirty = true;
	}

public:
	/**
	 * @brief Which projection this is
	 * @return Types::CameraProjection Orthographic
	 */
	[[nodiscard]] Types::CameraProjection GetProjection() const override { return Types::CameraProjection::Orthographic; }
	/**
	 * @brief The projection matrix, rebuilt first when a setting changed
	 * @return const glm::mat4& The matrix
	 */
	[[nodiscard]] const glm::mat4& GetProjectionMatrix() const override;
	/**
	 * @brief The viewport's width over its height
	 * @return f32 The aspect ratio
	 */
	[[nodiscard]] f32 GetAspectRatio() const override;
	/**
	 * @brief The near plane
	 * @return f32 Its distance
	 */
	[[nodiscard]] f32 GetNearClip() const override { return _nearClip; }
	/**
	 * @brief The far plane
	 * @return f32 Its distance
	 */
	[[nodiscard]] f32 GetFarClip() const override { return _farClip; }

private:
	/**
	 * @brief Rebuilds the matrix from the current settings
	 */
	void _Recalculate() const;

private:
	Types::ClipConvention _convention = Types::ClipConvention::None;
	mutable bool _dirty = true;

	f32 _nearClip = 0.0_f32;
	f32 _farClip = 0.0_f32;

	u32 _width = 0;
	u32 _height = 0;

	f32 _orthographicSize = 0.0_f32;

	mutable glm::mat4 _projection{1.0_f32};
};

}

#endif //CE_CORE_RENDER_CAMERA_PROJECTION_ORTHOGRAPHICCAMERAPROJECTION_HPP
