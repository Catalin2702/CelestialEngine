# CelestialEngine

**CelestialEngine** is an amateur 3D game engine written in **C++23**, built to explore modern rendering architectures
and high-performance scripting systems.

## 🔖 Version: 0.5.6

## 🚀 Key Features
* **Modern C++ Core:** memory managed through smart pointers and custom allocators.
* **RHI (`CE_RHI`):** a module of its own with device, buffers, pipelines, shaders, swapchain and an upload queue (textures filled without waiting for the copy: staging buffer and blit on a Metal queue of its own, a CPU fallback on OpenGL) for OpenGL and Metal; the renderer in `CE_Core` uses it through interfaces only, and the windows offer it an `RHI::I_Surface`.
* **Virtual File System (`CE_IO`):** `engine://`, `resources://` (read-only, files shipped with the app) and `config://`, `cache://` (read-write, per application) paths; errors through `std::expected`, atomic writes; asynchronous reads with `IO::AsyncFileReader`, on threads of its own.
* **Asynchronous work (`CE_Async`):** a `JobSystem` with priorities and fixed workers, RAII cancellation with `JobHandle` (`std::stop_source`), and a `MainThreadQueue` that brings results back to the main thread twice a `Tick` (at its start and after the present); C++20 coroutines on top (`Task`, `TaskScope`, `co_await jobs.Run(...)`, awaitable file reads), and promise-style continuations (`Chain` with `Then` / `Catch` over `std::expected`, `WhenAll`) whose steps go from worker to worker, so the Sandbox loads its logo - read, parse on a worker, create the texture - with one `co_await` and one trip to the main thread.
* **Shaders written once:** Vulkan-style GLSL sources (`Engine/Shaders`), compiled during the build by `CE_ShaderCompiler` (glslang → SPIR-V → SPIRV-Cross) into MSL for Metal (then `.metallib`) and GLSL 4.10 for OpenGL, with one reflection file per shader that the tests check against the C++ constants.
* **Application content:** `ce_configure_application(... CONTENT <dir>)` copies the app's files into `Resources/Content`, read through `resources://`.
* **Textures baked at build time:** `ce_configure_application(... TEXTURES <dir>)` runs `CE_TextureCompiler` on every image (PNG, JPEG, TGA, BMP) and ships a KTX 2.0 file with the whole mip chain, computed in linear light and in parallel; `Core::BakedTexture` reads it and the RHI uploads every level as it is (`MipSource::InitialData`), so nothing is decoded or computed when the texture is loaded.

## 🧩 Modules
Every module has its own README: what it holds, its usage rules and its dependencies. Each test folder's README says
what its tests cover.

| Module | What it does | Tests |
|--------|--------------|-------|
| [`CE_Async`](Engine/Source/Runtime/Async/README.md) | asynchronous work: `JobSystem`, `JobHandle`, `MainThreadQueue`, coroutines (`Task`, `TaskScope`, `Awaiter`), continuations (`Chain`, `WhenAll`) | [tests](Engine/Tests/Runtime/Async/README.md) |
| [`CE_Core`](Engine/Source/Runtime/Core/README.md) | `Application`, windows, input, layers, ImGui, renderer | [tests](Engine/Tests/Runtime/Core/README.md) |
| [`CE_Define`](Engine/Source/Runtime/Define/README.md) | shared macros: platform, export, `BIND_FN_*`, logging | [tests](Engine/Tests/Runtime/Define/README.md) |
| [`CE_Events`](Engine/Source/Runtime/Events/README.md) | the event types | [tests](Engine/Tests/Runtime/Events/README.md) |
| [`CE_IO`](Engine/Source/Runtime/IO/README.md) | virtual file system and asynchronous reads | [tests](Engine/Tests/Runtime/IO/README.md) |
| [`CE_Native`](Engine/Source/Runtime/Native/README.md) | the layer over the OS (Apple wrappers, DLL bootstrap) | [tests](Engine/Tests/Runtime/Native/README.md) |
| [`CE_RHI`](Engine/Source/Runtime/RHI/README.md) | abstraction over OpenGL and Metal | [tests](Engine/Tests/Runtime/RHI/README.md) |
| [`CE_Tools`](Engine/Source/Runtime/Tools/README.md) | logging | [tests](Engine/Tests/Runtime/Tools/README.md) |
| [`CE_Types`](Engine/Source/Runtime/Types/README.md) | the vocabulary: integers, glm, key, window and render enums | [tests](Engine/Tests/Runtime/Types/README.md) |
| [`CE_Utility`](Engine/Source/Runtime/Utility/README.md) | delegates, dispatchers, strings, chronometer | [tests](Engine/Tests/Runtime/Utility/README.md) |
| [`CE_Shaders`](Engine/Shaders/README.md) | the engine's shaders and their build | checked by [`CE_TestsRHI`](Engine/Tests/Runtime/RHI/README.md) |

### What an application imports

| Part | What it gives |
|------|---------------|
| [Launch](Engine/Source/Launch/README.md) | `<CelestialEngine/CelestialEngine.hpp>`, the umbrella of the whole engine, and `main()`, added to each application by `ce_configure_application` |

### Programs

Build-time tools, linked into no application.

| Program | What it does | Tests |
|---------|--------------|-------|
| [`CE_ShaderCompiler`](Engine/Source/Programs/ShaderCompiler/README.md) | compiles the shaders: GLSL → SPIR-V → MSL / GLSL 4.10, plus reflection | [tests](Engine/Tests/Programs/ShaderCompiler/README.md) |
| [`CE_TextureCompiler`](Engine/Source/Programs/TextureCompiler/README.md) | bakes an application's images into KTX 2.0 textures with their whole mip chain | [tests](Engine/Tests/Programs/TextureCompiler/README.md) |

Tests overview, commands and executables: [Engine/Tests](Engine/Tests/README.md) (CMake tests: [Engine/Tests/CMake](Engine/Tests/CMake/README.md)).

## 🛠 Tech Stack
* **Language:** C++23
* **Graphics API:** OpenGL, Metal
* **Build System:** CMake.
* **Third Party:** metal-cpp, spdlog, glfw3, glad, glm, Dear ImGui, stb, glslang, SPIRV-Cross, libktx, GoogleTest

## 📂 Project Structure
```text
├── CMakeLists.txt          # Top level: resolves the backends, includes Engine/CMake, adds the engine and the apps
├── CMakePresets.json       # Shared presets, one per toolchain (CMakeUserPresets.json: local variants)
├── Apps/
│   └── Sandbox/            # The engine's test bed: add_executable() + one ce_configure_application() call
│       ├── Content/        # Its own files, shipped in Resources/Content (resources://)
│       └── Textures/       # Its source images, baked to Resources/Content/Textures/*.ktx2 (TEXTURES)
├── Engine/
│   ├── CMake/              # Build machinery: CE_Config, output layout, ce_configure_application, backend selection
│   │   └── templates/      # Default Info.plist and entitlements of every application
│   ├── Source/
│   │   ├── Runtime/        # The modules every application links: Async, Core, Define, Events, IO, Native, RHI, Tools, Types,
│   │   │                   #   Utility; files in src/{include,interface,source}/CelestialEngine/<Module>/, so every header
│   │   │                   #   is included as <CelestialEngine/<Module>/...>
│   │   ├── Launch/         # CelestialEngine/CelestialEngine.hpp (src/include/, includes everything) and
│   │   │                   #   CelestialEngine/EntryPoint.cpp (src/source/): main(), added to each app by
│   │   │                   #   ce_configure_application - do NOT define your own
│   │   └── Programs/       # Build-time tools, linked into no application
│   │       ├── ShaderCompiler/  # CE_ShaderCompiler: GLSL -> SPIR-V -> MSL / GLSL 4.10 + reflection
│   │       └── TextureCompiler/ # CE_TextureCompiler: image -> KTX 2.0 with the whole mip chain
│   ├── Shaders/            # The shaders, written once (src/source/*.vert, *.frag); outputs in <build>/.../Generated
│   ├── Tests/              # GoogleTest suites (Runtime/<Module>), plus CMake, shader and texture compiler tests (CE_BUILD_TESTS)
│   └── ThirdParty/         # One folder per library: its CMake wrapper (CE_Vendor_*), plus the git submodule for
│                           #   ImGui (ImGui/imgui) and metal-cpp (MetalCpp/metal-cpp); submodules.txt pins them
├── Scripts/
│   ├── Build/              # build_all.sh (every toolchain x configuration, with tests); Platforms/Mac/create_xcode_proj.sh
│   ├── Maintenance/        # bump_updated_dates.sh, update_submodules.sh, git-hooks/ (pre-commit)
│   └── StaticAnalysis/     # clang-tidy, cppcheck
└── .exclude/               # Everything generated, git-ignored: build/<preset> (outputs in Out/<config>), tmp/
```

## 🐚 Scripts

Every script under `Scripts/` is portable bash, written for bash 3.2 (the one macOS ships): the same files run on
macOS, Linux and Git Bash on Windows, and need only git, perl, python and the tools they drive. The ones that can only
work on a Mac (the Xcode project, the Sandbox's `sips` icon script) sit in a `Platforms/Mac/` folder. `.gitattributes`
keeps them at LF line endings, which bash needs.

## 🪝 Git hooks

`Scripts/Maintenance/git-hooks/pre-commit` sets the banner's `Updated:` date to today in every staged file (and
`Created:` in the new ones) before each commit, in the index as well as on disk, so a partially staged file keeps its
unstaged hunks out of the commit. Git only runs it once the hooks folder is set, once per clone:

```bash
git config core.hooksPath Scripts/Maintenance/git-hooks
```

`git commit --no-verify` skips it for one commit.
<br><br>
