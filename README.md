# CelestialEngine

**CelestialEngine** è un game engine 3D amatoriale sviluppato in **C++23**, progettato per esplorare architetture di rendering moderne e sistemi di scripting ad alte prestazioni.

## 🔖 Version: 0.5.3

## 🚀 Key Features
* **Modern C++ Core:** Gestione della memoria tramite smart pointers e custom allocators.
* **RHI (`CE_RHI`):** modulo a sé con device, buffer, pipeline, shader e swapchain per OpenGL e Metal; il renderer in `CE_Core` lo usa solo tramite interfacce, e le finestre gli offrono una `RHI::I_Surface`.
* **Virtual File System (`CE_IO`):** percorsi `engine://`, `resources://` (sola lettura, file distribuiti con l'app) e `config://`, `cache://` (lettura/scrittura, per applicazione); errori tramite `std::expected`, scritture atomiche; letture asincrone con `IO::AsyncFileReader`, su thread propri.
* **Lavoro asincrono (`CE_Async`):** `JobSystem` con priorità e worker fissi, cancellazione RAII con `JobHandle` (`std::stop_source`), e `MainThreadQueue` per riportare i risultati sul thread principale all'inizio di ogni `Tick`; il Sandbox carica il logo leggendo, decodificando e creando la texture senza bloccare il frame.
* **Shader scritti una volta sola:** sorgenti GLSL in stile Vulkan (`Engine/Shaders`), compilati durante la build da `CE_ShaderCompiler` (glslang → SPIR-V → SPIRV-Cross) in MSL per Metal (poi `.metallib`) e GLSL 4.10 per OpenGL, con un file di riflessione per shader che i test confrontano con le costanti C++.
* **Contenuto dell'applicazione:** `ce_configure_application(... CONTENT <dir>)` copia i file dell'app in `Resources/Content`, letti tramite `resources://`.

## 🧩 Modules
Ogni modulo ha un suo README: cosa contiene, regole d'uso e dipendenze. Quello dei test dice cosa coprono.

| Modulo | Cosa fa | Test |
|--------|---------|------|
| [`CE_Async`](Engine/Source/Runtime/Async/README.md) | lavoro asincrono: `JobSystem`, `JobHandle`, `MainThreadQueue` | [test](Engine/Tests/Runtime/Async/README.md) |
| [`CE_Core`](Engine/Source/Runtime/Core/README.md) | `Application`, finestre, input, layer, ImGui, renderer | [test](Engine/Tests/Runtime/Core/README.md) |
| [`CE_Define`](Engine/Source/Runtime/Define/README.md) | macro comuni: piattaforma, export, `BIND_FN_*`, log | [test](Engine/Tests/Runtime/Define/README.md) |
| [`CE_Events`](Engine/Source/Runtime/Events/README.md) | i tipi degli eventi | [test](Engine/Tests/Runtime/Events/README.md) |
| [`CE_IO`](Engine/Source/Runtime/IO/README.md) | file system virtuale e letture asincrone | [test](Engine/Tests/Runtime/IO/README.md) |
| [`CE_Native`](Engine/Source/Runtime/Native/README.md) | lo strato verso il sistema operativo (wrapper Apple, bootstrap delle DLL) | [test](Engine/Tests/Runtime/Native/README.md) |
| [`CE_RHI`](Engine/Source/Runtime/RHI/README.md) | astrazione sopra OpenGL e Metal | [test](Engine/Tests/Runtime/RHI/README.md) |
| [`CE_Tools`](Engine/Source/Runtime/Tools/README.md) | logging | [test](Engine/Tests/Runtime/Tools/README.md) |
| [`CE_Types`](Engine/Source/Runtime/Types/README.md) | il vocabolario: interi, glm, enum di tasti, finestre e render | [test](Engine/Tests/Runtime/Types/README.md) |
| [`CE_Utility`](Engine/Source/Runtime/Utility/README.md) | delegate, dispatcher, stringhe, cronometro | [test](Engine/Tests/Runtime/Utility/README.md) |
| [Launch](Engine/Source/Launch/README.md) | umbrella `CelestialEngine.hpp` e `main()` delle applicazioni | - |
| [`CE_ShaderCompiler`](Engine/Source/Programs/ShaderCompiler/README.md) | compila gli shader durante la build | [test](Engine/Tests/Programs/ShaderCompiler/README.md) |
| [Shaders](Engine/Shaders/README.md) | i sorgenti degli shader e la loro build | - |

Panoramica dei test, comandi ed eseguibili: [Engine/Tests](Engine/Tests/README.md) (test CMake: [Engine/Tests/CMake](Engine/Tests/CMake/README.md)).

## 🛠 Tech Stack
* **Language:** C++23
* **Graphics API:** OpenGL, Metal
* **Build System:** CMake.
* **Third Party:** metal-cpp, spdlog, glfw3, glad, glm, Dear ImGui, stb, glslang, SPIRV-Cross, GoogleTest

## 📂 Project Structure
```text
├── CMakeLists.txt          # Top level: resolves the backends, includes Engine/CMake, adds the engine and the apps
├── CMakePresets.json       # Shared presets, one per toolchain (CMakeUserPresets.json: local variants)
├── Apps/
│   └── Sandbox/            # The engine's test bed: add_executable() + one ce_configure_application() call
│       └── Content/        # Its own files, shipped in Resources/Content (resources://)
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
│   │       └── ShaderCompiler/  # CE_ShaderCompiler: GLSL -> SPIR-V -> MSL / GLSL 4.10 + reflection
│   ├── Shaders/            # The shaders, written once (src/source/*.vert, *.frag); outputs in <build>/.../Generated
│   ├── Tests/              # GoogleTest suites (Runtime/<Module>), plus CMake and shader compiler tests (CE_BUILD_TESTS)
│   └── ThirdParty/         # One folder per library: its CMake wrapper (CE_Vendor_*), plus the git submodule for
│                           #   ImGui (ImGui/imgui) and metal-cpp (MetalCpp/metal-cpp); submodules.txt pins them
├── Scripts/
│   ├── Build/              # build_all.sh (every toolchain x configuration, with tests), create_xcode_proj.sh
│   ├── Maintenance/        # bump_updated_dates.sh, update_submodules.sh
│   └── StaticAnalysis/     # clang-tidy, cppcheck
└── .exclude/               # Everything generated, git-ignored: build/<preset> (outputs in Out/<config>), tmp/
```
