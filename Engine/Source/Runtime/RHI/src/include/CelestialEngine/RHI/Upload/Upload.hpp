//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Upload
// File: Upload.hpp
// Created by: Catalin Chirosca
// Created: 2026-12-07
// Updated by: Catalin Chirosca
// Updated: 2026-12-07
//

#pragma once

#ifndef CE_RHI_UPLOAD_UPLOAD_HPP
#define CE_RHI_UPLOAD_UPLOAD_HPP

#include "CelestialEngine/Define/Config.hpp"

#include "CelestialEngine/RHI/Upload/I_UploadQueue.hpp"

#if CE_RENDER_OPENGL
#include "CelestialEngine/RHI/Upload/Platforms/Common/OpenGl/OpenGlUploadQueue.hpp"
#endif

#if CE_RENDER_METAL
#include "CelestialEngine/RHI/Upload/Platforms/Mac/Metal/MetalUploadQueue.hpp"
#endif

#endif //CE_RHI_UPLOAD_UPLOAD_HPP
