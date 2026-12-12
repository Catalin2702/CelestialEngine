# CelestialEngine

**CelestialEngine** is an amateur 3D game engine written in **C++23**, built to explore modern rendering architectures
and high-performance scripting systems.

## 🔖 Version: 0.5.10

## 🚀 Key Features
* **Modern C++ Core:** memory managed through smart pointers and custom allocators.
* **RHI (`CE_RHI`):** a module of its own with device, buffers, pipelines, shaders, swapchain and an upload queue (textures filled without waiting for the copy: staging buffer and blit on a Metal queue of its own, a CPU fallback on OpenGL; on Metal also straight from a file) for OpenGL and Metal; the renderer in `CE_Core` uses it through interfaces only, and the windows offer it an `RHI::I_Surface`.
* **Virtual File System (`CE_IO`):** `engine://`, `resources://` (read-only, files shipped with the app) and `config://`, `cache://` (read-write, per application) paths; errors through `std::expected`, atomic writes; asynchronous reads with `IO::AsyncFileReader`, on threads of its own.
* **Asynchronous work (`CE_Async`):** a `JobSystem` with priorities and fixed workers, RAII cancellation with `JobHandle` (`std::stop_source`), and a `MainThreadQueue` that brings results back to the main thread twice a `Tick` (at its start and after the present); C++20 coroutines on top (`Task`, `TaskScope`, `co_await jobs.Run(...)`, awaitable file reads), and promise-style continuations (`Chain` with `Then` / `Catch` over `std::expected`, `WhenAll`) whose steps go from worker to worker, so the Sandbox loads its logo - read, parse on a worker, create the texture - with one `co_await` and one trip to the main thread.
* **Shaders written once:** Vulkan-style GLSL sources (`Engine/Shaders`), compiled during the build by `CE_ShaderCompiler` (glslang → SPIR-V → SPIRV-Cross) into MSL for Metal (then `.metallib`) and GLSL 4.10 for OpenGL, with one reflection file per shader that the tests check against the C++ constants.
* **Application content:** `ce_configure_application(... CONTENT <dir>)` ships the app's files into `Resources/Content`, read through `resources://`.
* **Textures loaded by the GPU:** `TEXTURE_FORMATS astc` in the same call ships, beside each baked texture, a copy already in the GPU's format (`Albedo.astc.ktx2`); on Metal `I_UploadQueue::UploadTextureFromFile` loads its levels from the file straight into the texture (`MTLIOCommandQueue`), with no transcoding and no staging buffer. Elsewhere the UASTC file is transcoded as before.
* **Textures baked at build time:** every image of `CONTENT` (PNG, JPEG, TGA, BMP) goes through `CE_TextureCompiler` where it sits - `Models/Rock/Albedo.png` becomes `resources://Models/Rock/Albedo.ktx2` - and ships as a KTX 2.0 file with the whole mip chain, computed in linear light and in parallel, encoded to UASTC and compressed with zstd (`--encoding raw` keeps RGBA8). An optional `<image>.texture.json` next to the image (`{ "bake": false }`, `{ "colorSpace": "linear" }`) changes how, checked strictly at configure time; `Core::BakedTexture` reads it on a worker and transcodes it to the best block format the device samples (ASTC 4x4, else BC7, else BC3, else RGBA8), and the RHI uploads every level as it is (`MipSource::InitialData`), so no image is decoded and no mip computed when the texture is loaded.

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
│       └── Content/        # Its own files, shipped in Resources/Content (resources://); images baked to .ktx2 in place
│                           #   (and to .astc.ktx2, TEXTURE_FORMATS),
│                           #   <image>.texture.json beside an image for its settings
├── Engine/
│   ├── CMake/              # Build machinery: CE_Config, output layout, ce_configure_application, backend selection
│   │   ├── schemas/        # JSON Schemas of the engine's settings files (texture-settings.schema.json), for the IDE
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

## 🧰 IDE setup: texture settings schema

Each image of an application's `CONTENT` may have a settings file next to it, `<image>.texture.json` (e.g.
`Logo.png.texture.json`): a JSON object with two optional members, `"bake"` (`true` / `false`, default `true`) and
`"colorSpace"` (`"srgb"` / `"linear"`, default `"srgb"`). The configure step reads it strictly - an unknown member, a
wrong type or a wrong value stops it - but only when CMake runs. To get the same checks, and completion, while typing,
map the schema in `Engine/CMake/schemas/texture-settings.schema.json` to `*.texture.json` once per clone:

- **CLion / other JetBrains IDEs:** *Settings > Languages & Frameworks > Schemas and DTDs > JSON Schema Mappings*, `+`,
  schema file `Engine/CMake/schemas/texture-settings.schema.json`, draft 2020-12, file path pattern `*.texture.json`.
  The mapping lives in `.idea/`, which is not committed, so every clone sets it up again.
- **VS Code:** in the workspace's `.vscode/settings.json`:
  ```json
  "json.schemas": [
  	{ "fileMatch": ["*.texture.json"], "url": "./Engine/CMake/schemas/texture-settings.schema.json" }
  ]
  ```

Do not write a `"$schema"` member in the settings files to link it instead: the configure step does not know that
member and refuses the file. The schema and `ce_read_texture_settings` (`Engine/CMake/CEApplication.cmake`) describe
the same rules: a new setting goes into both.
<br><br>
