//
// Module: CelestialEngine/Engine/Source/Runtime/Core/CMD
// File: CommandLine.cpp
// Created by: Catalin Chirosca
// Created: 2026-11-03
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#include "CelestialEngine/Core/CMD/CommandLine.hpp"

#include "CelestialEngine/Core/CMD/Window.hpp"
#include "CelestialEngine/Core/Config/Config.hpp"

#include <utility>


namespace CE::Core {

void InitFromCommandLine(const int argc, const char* argv[], const std::string_view windowTitle) {
	// Validated before it is stored: Config never holds a window this build cannot open.
	auto windowProps = ParseWindowArgs(argc, argv);
	windowProps.title = windowTitle;
	ValidateWindowProps(windowProps);
	Config::SetWindowProps(std::move(windowProps));
}

}
