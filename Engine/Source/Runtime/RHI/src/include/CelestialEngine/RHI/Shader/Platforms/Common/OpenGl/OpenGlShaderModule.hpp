//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Shader/Platforms/Common/OpenGl
// File: OpenGlShaderModule.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-30
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#pragma once

#ifndef CE_RHI_SHADER_OPENGLSHADERMODULE_HPP
#define CE_RHI_SHADER_OPENGLSHADERMODULE_HPP

#include "CelestialEngine/RHI/Shader/I_ShaderModule.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Render/Shader.hpp"

#include <string>


namespace CE::RHI {

struct ShaderModuleDescriptor;

/**
 * @class OpenGlShaderModule
 * @brief A single GLSL stage compiled into an OpenGL shader object
 * @details Owns the shader name returned by OpenGlShaderCompiler and keeps it alive until every pipeline that linked
 *			it is gone - GL only frees a shader once it is detached from all programs, so several pipelines can share
 *			one module safely. Move-only: two objects deleting the same shader name would be a f64-delete
 */
class CE_RHI_API OpenGlShaderModule final: public I_ShaderModuleBase<Types::GraphicsApi::OpenGL> {
public:
	/**
	 * @brief Finds the GLSL file the descriptor's name stands for and compiles it into an OpenGL shader object
	 * @param descriptor Stage and name of the shader to build
	 * @details Resolving the name is done here rather than by the caller: `<name>.glsl` among the shaders the
	 *			packaging shipped. The entry point is not asked for at all - GLSL always enters at main.
	 *
	 *			A file that is missing, empty or does not compile is logged - with the GLSL info log - and leaves the module
	 *			invalid (IsValid). Throws std::runtime_error only for a caller's mistake: a stage OpenGL does not have, or
	 *			an empty name
	 */
	explicit OpenGlShaderModule(const ShaderModuleDescriptor& descriptor);

	OpenGlShaderModule(const OpenGlShaderModule&) = delete;
	/**
	 * @brief Takes the GL shader over; the moved-from one holds none
	 * @param other The OpenGlShaderModule to move from
	 */
	OpenGlShaderModule(OpenGlShaderModule&& other) noexcept;

	/**
	 * @brief Deletes the GL shader
	 */
	~OpenGlShaderModule() override;

public:
	OpenGlShaderModule& operator = (const OpenGlShaderModule&) = delete;
	/**
	 * @brief Releases the GL shader this one holds, then takes the other's over
	 * @param other The OpenGlShaderModule to move from
	 * @return OpenGlShaderModule& This OpenGlShaderModule
	 */
	OpenGlShaderModule& operator = (OpenGlShaderModule&& other) noexcept;

public:
	/**
	 * @brief The stage the module is for
	 * @return Types::ShaderType Its stage
	 */
	[[nodiscard]] Types::ShaderType GetStage() const override { return _stage; }
	/**
	 * @brief The entry point the module was created with
	 * @return std::string_view Its name
	 */
	[[nodiscard]] std::string_view GetEntryPoint() const override { return _entryPoint; }
	/**
	 * @brief Whether the shader compiled
	 * @return bool True when there is a GL shader
	 */
	[[nodiscard]] bool IsValid() const override { return _shaderId != 0; }

	/**
	 * @brief Gets the OpenGL shader object name, for OpenGlPipelineState to attach
	 * @details Backend-specific on purpose, hence absent from I_ShaderModule: the pipeline downcasts to reach it
	 */
	[[nodiscard]] u32 GetShaderId() const { return _shaderId; }

private:
	std::string _entryPoint;
	u32 _shaderId = 0;
	Types::ShaderType _stage = Types::ShaderType::None;
};

}

#endif //CE_RHI_SHADER_OPENGLSHADERMODULE_HPP
