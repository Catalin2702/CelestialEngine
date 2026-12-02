//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Shader/Platforms/Common/OpenGl
// File: OpenGlShaderModule.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-30
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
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
 *			one module safely. Move-only: two objects deleting the same shader name would be a f64-delete.
 */
class CE_RHI_API OpenGlShaderModule final: public I_ShaderModuleBase<Types::GraphicsApi::OpenGL> {
public:
	/**
	 * @brief Finds the GLSL file the descriptor's name stands for and compiles it into an OpenGL shader object
	 * @param descriptor Stage and name of the shader to build
	 * @details Resolving the name is done here rather than by the caller: `<name>.glsl` among the shaders the
	 *			packaging shipped. The entry point is not asked for at all - GLSL always enters at main.
	 *
	 *			Throws std::runtime_error when the stage is one OpenGL does not have, when the name is empty, when
	 *			there is no such file or it is empty, or when compilation fails - the compiler logs the GLSL info log
	 *			before rethrowing.
	 */
	explicit OpenGlShaderModule(const ShaderModuleDescriptor& descriptor);

	OpenGlShaderModule(const OpenGlShaderModule&) = delete;
	OpenGlShaderModule(OpenGlShaderModule&& other) noexcept;

	~OpenGlShaderModule() override;

public:
	OpenGlShaderModule& operator = (const OpenGlShaderModule&) = delete;
	OpenGlShaderModule& operator = (OpenGlShaderModule&& other) noexcept;

public:
	[[nodiscard]] Types::ShaderType GetStage() const override { return _stage; }
	[[nodiscard]] std::string_view GetEntryPoint() const override { return _entryPoint; }
	[[nodiscard]] bool IsValid() const override { return _shaderId != 0; }

	/**
	 * @brief Gets the OpenGL shader object name, for OpenGlPipelineState to attach
	 * @details Backend-specific on purpose, hence absent from I_ShaderModule: the pipeline downcasts to reach it.
	 */
	[[nodiscard]] u32 GetShaderId() const { return _shaderId; }

private:
	std::string _entryPoint;
	u32 _shaderId = 0;
	Types::ShaderType _stage = Types::ShaderType::None;
};

}

#endif //CE_RHI_SHADER_OPENGLSHADERMODULE_HPP
