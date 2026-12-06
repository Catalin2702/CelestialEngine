//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Texture/Platforms/Common/OpenGl
// File: OpenGlSampler.hpp
// Created by: Catalin Chirosca
// Created: 2026-11-27
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#pragma once

#ifndef CE_RHI_TEXTURE_OPENGLSAMPLER_HPP
#define CE_RHI_TEXTURE_OPENGLSAMPLER_HPP

#include "CelestialEngine/RHI/Texture/I_Sampler.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Types.hpp"


namespace CE::RHI {

/**
 * @class OpenGlSampler
 * @brief A GL sampler object
 * @details Bound to a texture unit with glBindSampler, it overrides the filtering and wrap parameters of whatever
 *			texture is bound to the same unit - which is what lets one OpenGlTexture be read with any sampler, and the
 *			composite keep its own nearest/clamp parameters by binding none
 */
class CE_RHI_API OpenGlSampler: public I_SamplerBase<Types::GraphicsApi::OpenGL> {
public:
	/**
	 * @brief Creates the GL sampler object
	 * @param descriptor Filters and address modes
	 */
	explicit OpenGlSampler(const SamplerDescriptor& descriptor);

	OpenGlSampler(const OpenGlSampler&) = delete;
	/**
	 * @brief Takes the GL sampler over; the moved-from one holds none
	 * @param other The OpenGlSampler to move from
	 */
	OpenGlSampler(OpenGlSampler&& other) noexcept;

	/**
	 * @brief Deletes the GL sampler
	 */
	~OpenGlSampler() override;

public:
	OpenGlSampler& operator = (const OpenGlSampler&) = delete;
	/**
	 * @brief Releases the GL sampler this one holds, then takes the other's over
	 * @param other The OpenGlSampler to move from
	 * @return OpenGlSampler& This OpenGlSampler
	 */
	OpenGlSampler& operator = (OpenGlSampler&& other) noexcept;

public:
	/**
	 * @brief The GL name of the sampler
	 * @return u32 The sampler object
	 */
	[[nodiscard]] u32 GetSampler() const { return _nativeSampler; }

private:
	u32 _nativeSampler = 0;
};

}

#endif //CE_RHI_TEXTURE_OPENGLSAMPLER_HPP
