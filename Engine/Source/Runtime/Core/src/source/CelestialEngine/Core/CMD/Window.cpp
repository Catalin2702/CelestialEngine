//
// Module: CelestialEngine/Engine/Source/Runtime/Core/CMD
// File: Window.cpp
// Created by: Catalin Chirosca
// Created: 2026-02-21
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

#include "CelestialEngine/Core/CMD/Window.hpp"

#include "CelestialEngine/Tools/Tools.hpp"
#include "CelestialEngine/Types/Window/WindowProps.hpp"
#include "CelestialEngine/Utility/Manipulation/String.hpp"

#include <array>
#include <format>
#include <stdexcept>
#include <string>

namespace CE::Core {

namespace {

/**
 * @brief Parses the numeric value of an option
 * @details `label` names it in the thrown message ("Invalid width parameter: ...")
 */
unsigned int ParseUnsigned(const std::string& arg, const char* value, const std::string& label) {
	try {
		return static_cast<unsigned int>(std::stoi(value));
	}
	catch (const std::invalid_argument& invalidArgument) {
		CE_CORE_ERROR("Error retrieving {0} parameter with value '{1}'.\nError: {2}", arg, value, invalidArgument.what());
		throw std::runtime_error("Invalid " + label + " parameter: " + std::string(value));
	}
	catch (const std::out_of_range& ofRange) {
		CE_CORE_ERROR("Error retrieving {0} parameter with value '{1}'.\nError: {2}", arg, value, ofRange.what());
		// Capitalised because it starts the message: "Width parameter out of range: ..."
		std::string capitalised = label;
		capitalised.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(capitalised.front())));
		throw std::runtime_error(capitalised + " parameter out of range: " + std::string(value));
	}
}

/**
 * @brief Parses the -g value, case-insensitively
 * @param value The argument
 * @return Types::GraphicsApi The API it names; throws on an unknown name
 */
Types::GraphicsApi ParseGraphicsApi(const char* value) {
	const std::string apiArg = Utility::ToLowerCase(value);
	if (apiArg == "opengl")
		return Types::GraphicsApi::OpenGL;
	if (apiArg == "metal")
		return Types::GraphicsApi::Metal;
	if (apiArg == "vulkan")
		return Types::GraphicsApi::Vulkan;
	if (apiArg == "directx11" or apiArg == "dx11" or apiArg == "d3d11")
		return Types::GraphicsApi::DirectX11;
	if (apiArg == "directx12" or apiArg == "dx12" or apiArg == "d3d12")
		return Types::GraphicsApi::DirectX12;

	const auto fallback = Types::GetDefaultGraphicsApi();
	CE_CORE_WARN("Unsupported graphics API specified: ({0}). Defaulting to {1}.", value, fallback);
	return fallback;
}

/**
 * @brief Parses -wa
 * @details `graphicsApi` is what an unknown value falls back to the pairing of
 */
Types::WindowApi ParseWindowApi(const char* value, const Types::GraphicsApi graphicsApi) {
	const std::string apiArg = Utility::ToLowerCase(value);
	if (apiArg == "glfw")
		return Types::WindowApi::GLFW;
	if (apiArg == "win32")
		return Types::WindowApi::Win32;
	if (apiArg == "x11")
		return Types::WindowApi::X11;
	if (apiArg == "cocoa")
		return Types::WindowApi::Cocoa;

	const auto fallback = Types::GetDefaultWindowApi(graphicsApi);
	CE_CORE_WARN("Unsupported window API specified: ({0}). Defaulting to {1}.", value, fallback);
	return fallback;
}

/**
 * @brief Every graphics API this build contains, comma-separated, for error messages
 */
std::string CompiledGraphicsApis() {
	constexpr std::array all{Types::GraphicsApi::OpenGL, Types::GraphicsApi::Metal, Types::GraphicsApi::Vulkan, Types::GraphicsApi::DirectX11, Types::GraphicsApi::DirectX12};
	std::string names;
	for (const auto api: all) {
		if (not Types::IsGraphicsApiCompiled(api))
			continue;
		if (not names.empty())
			names += ", ";
		names += format_as(api);
	}
	return names;
}

/**
 * @brief Every window API this build contains, comma-separated, for error messages
 */
std::string CompiledWindowApis() {
	constexpr std::array all{Types::WindowApi::GLFW, Types::WindowApi::Cocoa, Types::WindowApi::Win32, Types::WindowApi::X11, Types::WindowApi::Wayland};
	std::string names;
	for (const auto api: all) {
		if (not Types::IsWindowApiCompiled(api))
			continue;
		if (not names.empty())
			names += ", ";
		names += format_as(api);
	}
	return names;
}

}

Types::WindowProps ParseWindowArgs(const int argc, const char* argv[]) {
	unsigned int width = 1280;
	unsigned int height = 720;
	auto VSync = true;
	unsigned int refreshRate = 0;
	auto graphicsApi = Types::GetDefaultGraphicsApi();

	// Resolved after the loop: the default window depends on the graphics API, and -g may come after -wa
	const char* windowApiArg = nullptr;

	// Start from 1 to skip executable path
	for (int i = 1; i < argc; ++i) {
		const std::string arg = Utility::ToLowerCase(argv[i]);
		// Every supported option takes a value, so an option in last position is as unsupported as an unknown one

		if (const bool hasValue = i + 1 < argc; (arg == "--width" or arg == "-w") and hasValue) {
			width = ParseUnsigned(arg, argv[++i], "width");
		}
		else if ((arg == "--height" or arg == "-h") and hasValue) {
			height = ParseUnsigned(arg, argv[++i], "height");
		}
		else if ((arg == "--vsync" or arg == "-v") and hasValue) {
			const std::string vsyncArg = Utility::ToLowerCase(argv[++i]);
			VSync = (vsyncArg == "true" or vsyncArg == "1");
		}
		else if ((arg == "--refresh" or arg == "-r") and hasValue) {
			refreshRate = ParseUnsigned(arg, argv[++i], "refresh");
		}
		else if ((arg == "--graphics-api" or arg == "-g") and hasValue) {
			graphicsApi = ParseGraphicsApi(argv[++i]);
		}
		else if ((arg == "--window-api" or arg == "-wa") and hasValue) {
			windowApiArg = argv[++i];
		}
		else {
			CE_CORE_WARN("The parameter: ({0}) is not supported", argv[i]);
			// Skips the parameter value
			if (hasValue and not std::string(argv[i + 1]).starts_with('-'))
				++i;
		}
	}
	const auto windowApi = windowApiArg ? ParseWindowApi(windowApiArg, graphicsApi) : Types::GetDefaultWindowApi(graphicsApi);

	// No title: it is the application's (its BUNDLE_NAME), not the user's to choose. InitFromCommandLine sets it
	return {std::string{}, width, height, VSync, refreshRate, graphicsApi, windowApi};
}

void ValidateWindowProps(const Types::WindowProps& windowProps) {
	// Thrown without logging: it runs from InitFromCommandLine, called by main(), which reports what it catches - at critical level, so the
	// message survives even in Dist, where an error-level log here would be compiled out
	const auto graphicsApi = windowProps.graphicsApi;
	const auto windowApi = windowProps.windowApi;

	if (not Types::IsGraphicsApiCompiled(graphicsApi)) [[unlikely]] {
		const auto error = std::format(
			"Graphics API {} is not compiled into this build (CE_RENDER_BACKENDS). Available: {}.",
			graphicsApi, CompiledGraphicsApis());
		throw std::runtime_error(error);
	}

	if (not Types::IsWindowApiCompiled(windowApi)) [[unlikely]] {
		const auto error = std::format(
			"Window API {} is not compiled into this build (it follows CE_RENDER_BACKENDS). Available: {}.",
			windowApi, CompiledWindowApis());
		throw std::runtime_error(error);
	}

	if (not Types::IsGraphicsApiCompatible(graphicsApi, windowApi)) [[unlikely]] {
		const auto error = std::format(
			"Graphics API {} cannot render into a {} window; {} pairs with {}.",
			graphicsApi, windowApi, graphicsApi, Types::GetDefaultWindowApi(graphicsApi));
		throw std::runtime_error(error);
	}
}

}
