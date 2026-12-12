//
// Module: CelestialEngine/Engine/Source/Runtime/RHI/Shader/Platforms/Mac/Metal
// File: MetalShaderModule.hpp
// Created by: Catalin Chirosca
// Created: 2026-08-30
// Updated by: Catalin Chirosca
// Updated: 2026-12-12
//

#pragma once

#ifndef CE_RHI_SHADER_METALSHADERMODULE_HPP
#define CE_RHI_SHADER_METALSHADERMODULE_HPP

#include "CelestialEngine/RHI/Shader/I_ShaderModule.hpp"
#include "CelestialEngine/Define/DynamicLinker.hpp"
#include "CelestialEngine/Types/Render/Shader.hpp"

#include <string>


namespace MTL {
class Function;
}

namespace CE::RHI {

class MetalShaderLibrary;
struct ShaderModuleDescriptor;

/**
 * @class MetalShaderModule
 * @brief One entry point of the compiled .metallib, resolved into an MTL::Function
 * @details Metal has no compilation step at this level - the .metallib is built by CMake - so a module is a lookup:
 *			the descriptor's name is turned into the entry point that implements it, and the library already holds the
 *			function under that name. The function is retained, so a module stays valid even if the library it came
 *			from is destroyed first. Move-only, like its OpenGL twin
 */
class CE_RHI_API MetalShaderModule final: public I_ShaderModuleBase<Types::GraphicsApi::Metal> {
public:
	/**
	 * @brief Resolves the descriptor's name into an entry point and looks it up in the given library
	 * @param library The loaded .metallib to look the entry point up in
	 * @param descriptor Stage and name of the shader to resolve
	 * @details Resolving the name is done here rather than by the caller: it becomes `<name>Main` in the language's
	 *			own casing, and nothing is compiled - the .metallib was built ahead of time.
	 *
	 *			A library that holds no function under the resolved name is logged and leaves the module invalid (IsValid).
	 *			Throws std::runtime_error only for a caller's mistake: a stage Metal does not have, or an empty name
	 */
	MetalShaderModule(const MetalShaderLibrary& library, const ShaderModuleDescriptor& descriptor);

	MetalShaderModule(const MetalShaderModule&) = delete;
	/**
	 * @brief Takes the function over; the moved-from one holds none
	 * @param other The MetalShaderModule to move from
	 */
	MetalShaderModule(MetalShaderModule&& other) noexcept;

	/**
	 * @brief Releases the function
	 */
	~MetalShaderModule() override;

public:
	MetalShaderModule& operator = (const MetalShaderModule&) = delete;
	/**
	 * @brief Releases the function this one holds, then takes the other's over
	 * @param other The MetalShaderModule to move from
	 * @return MetalShaderModule& This MetalShaderModule
	 */
	MetalShaderModule& operator = (MetalShaderModule&& other) noexcept;

public:
	/**
	 * @brief The stage the module is for
	 * @return Types::ShaderType Its stage
	 */
	[[nodiscard]] Types::ShaderType GetStage() const override { return _stage; }
	/**
	 * @brief The entry point the module was created with
	 * @return std::string_view The function's name
	 */
	[[nodiscard]] std::string_view GetEntryPoint() const override { return _entryPoint; }
	/**
	 * @brief Whether the function was found in the library
	 * @return bool True when there is a function
	 */
	[[nodiscard]] bool IsValid() const override { return _function != nullptr; }

	/**
	 * @brief Gets the retained Metal function, for MetalPipelineState to hand to the pipeline descriptor
	 * @details Backend-specific on purpose, hence absent from I_ShaderModule: the pipeline downcasts to reach it
	 */
	[[nodiscard]] MTL::Function* GetFunction() const { return _function; }

private:
	std::string _entryPoint;
	MTL::Function* _function = nullptr;  ///< Retained by this module, released in the destructor
	Types::ShaderType _stage = Types::ShaderType::None;
};

}

#endif //CE_RHI_SHADER_METALSHADERMODULE_HPP
