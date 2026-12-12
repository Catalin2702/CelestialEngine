//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Upload/Platforms/Common/OpenGl
// File: OpenGlUploadQueue.cpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#include "CelestialEngine/RHI/Upload/Platforms/Common/OpenGl/OpenGlUploadQueue.hpp"
#include "CelestialEngine/RHI/Texture/Platforms/Common/OpenGl/OpenGlTexture.hpp"
#include "CelestialEngine/Tools/Log/Log.hpp"

#include <memory>
#include <stdexcept>


namespace CE::RHI {

TextureUpload OpenGlUploadQueue::UploadTexture(const TextureDescriptor& descriptor) {
	// The same refusal on every backend: an upload of nothing would be a CreateTexture with a misleading name
	if (descriptor.initialData.empty()) [[unlikely]] {
		constexpr auto error = "OpenGlUploadQueue::UploadTexture: An upload needs initial data!";
		CE_CORE_ERROR(error);
		throw std::runtime_error(error);
	}

	// The texture validates the rest and throws on its own. The default ticket is one the queue has always reached
	return {
		.texture = std::make_shared<OpenGlTexture>(descriptor),
		.ticket = {}
	};
}

std::optional<TextureUpload> OpenGlUploadQueue::UploadTextureFromFile(const TextureDescriptor&, const TextureFileSource&) {
	// A caller that asked SupportsFileUploads first never gets here: reading the file and calling UploadTexture is its
	// job, since it is the one that knows the file's format
	constexpr auto error = "OpenGlUploadQueue::UploadTextureFromFile: OpenGL cannot load a texture from a file!";
	CE_CORE_ERROR(error);
	throw std::runtime_error(error);
}

}
