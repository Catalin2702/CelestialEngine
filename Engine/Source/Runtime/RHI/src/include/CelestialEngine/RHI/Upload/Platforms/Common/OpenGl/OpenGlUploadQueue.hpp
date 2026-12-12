//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Upload/Platforms/Common/OpenGl
// File: OpenGlUploadQueue.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#pragma once

#ifndef CE_RHI_UPLOAD_OPENGLUPLOADQUEUE_HPP
#define CE_RHI_UPLOAD_OPENGLUPLOADQUEUE_HPP

#include "CelestialEngine/RHI/Upload/I_UploadQueue.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"


namespace CE::RHI {

/**
 * @class OpenGlUploadQueue
 * @brief The CPU fallback: every upload is a glTexImage2D on the spot, and every ticket is complete when handed out
 * @details OpenGL has one context, current on one thread, and no queue of its own to copy on. What it does have is
 *			a driver that takes the texels before glTexImage2D returns and orders that copy before every draw issued
 *			after it on the same context - so the ordering a ticket exists to express is already guaranteed, and the
 *			queue has nothing to wait for
 */
class CE_RHI_API OpenGlUploadQueue final: public I_UploadQueueBase<Types::GraphicsApi::OpenGL> {
public:
	/**
	 * @brief Creates the texture with its texels and its mip chain, the way CreateTexture does
	 * @param descriptor The texture, initial data included
	 * @return TextureUpload The texture and a ticket that is already complete
	 */
	[[nodiscard]] TextureUpload UploadTexture(const TextureDescriptor& descriptor) override;

	/**
	 * @brief False: OpenGL has no way for the GPU to read a file, every texel goes through glTexImage2D
	 * @return bool False
	 */
	[[nodiscard]] bool SupportsFileUploads() const override { return false; }

	/**
	 * @brief Refuses: see SupportsFileUploads. Throws std::runtime_error
	 * @return std::optional<TextureUpload> Never returns
	 */
	[[nodiscard]] std::optional<TextureUpload> UploadTextureFromFile(const TextureDescriptor&, const TextureFileSource&) override;

public:
	/**
	 * @brief Nothing to send: every upload went to the driver when it was made
	 */
	void Submit() override {}

public:
	/**
	 * @brief Always true: see the class comment
	 * @return bool True
	 */
	[[nodiscard]] bool IsComplete(UploadTicket) const override { return true; }
};

}

#endif //CE_RHI_UPLOAD_OPENGLUPLOADQUEUE_HPP
