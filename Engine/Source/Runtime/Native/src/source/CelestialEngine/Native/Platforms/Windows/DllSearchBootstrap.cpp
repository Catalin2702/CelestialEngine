//
// Module: CelestialEngine/Engine/Source/Runtime/Native/Platforms/Windows
// File: DllSearchBootstrap.cpp
// Created by: Catalin Chirosca
// Created: 2026-08-18
// Updated by: Catalin Chirosca
// Updated: 2026-12-06
//

// Registers the executable's DLL/ subfolder as an additional DLL search directory before any
// delay-loaded CE_* module DLL is first touched. The engine DLLs live in DLL/ rather than next to
// the executable, and unlike Linux's RPATH the Windows loader has no notion of "also look in this
// subfolder relative to me" - it only searches the executable's own directory, system directories
// and PATH. Compiled directly into every executable that needs it (see ce_enable_dll_bootstrap in
// CelestialEngineMacros.cmake) so the registration below runs as a global static initializer,
// ahead of main(), regardless of which executable (an application or a Tests/*.exe) it ends up in

#include <Windows.h>

#include <filesystem>
#include <system_error>


namespace {

/**
 * @brief Adds the DLL/ folder beside the executable, or one level up for the tests, to the loader's search directories
 */
void RegisterDllSearchDirectory() {
	wchar_t exePath[MAX_PATH];
	const auto length = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
	if (length == 0 || length == MAX_PATH) [[unlikely]]
		return;

	const auto exeDirectory = std::filesystem::path(exePath).parent_path();

	// An application's .exe sits directly in <build>/Out/<config>/, so its DLL/ folder is a
	// direct sibling; the Tests/*.exe sit one level deeper in .../Tests/, so theirs is one
	// level up. Probing both means every caller of ce_enable_dll_bootstrap "just works"
	// regardless of which subfolder it itself lives in
	for (const auto& candidate: {exeDirectory / L"DLL", exeDirectory.parent_path() / L"DLL"}) {
		if (std::error_code errorCode; std::filesystem::is_directory(candidate, errorCode)) [[likely]] {
			SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
			AddDllDirectory(candidate.c_str());
			return;
		}
	}
}

const struct DllSearchBootstrap {
	/**
	 * @brief Registers the DLL folder: the constructor of a global, so it runs before main()
	 */
	DllSearchBootstrap() { RegisterDllSearchDirectory(); }
} dllSearchBootstrap;

}
