# CelestialEngine Tests

This folder holds the engine's tests. It sits inside `Engine/` because the tests belong to the engine: they follow it
when another project includes it, and `-DCE_BUILD_TESTS=OFF` turns them off.

## Layout

The test tree mirrors `Engine/Source/Runtime/`: every engine module has its folder, with the same inner path as its
sources (`src/<Module>/<Area>/Platforms/<OS>/<API>/`).

```
Engine/Tests/
├── CMake/                 # Tests of the engine's CMake code (cmake -P scripts)
├── Programs/
│   ├── ShaderCompiler/    # Tests of CE_ShaderCompiler
│   └── TextureCompiler/   # Tests of CE_TextureCompiler
└── Runtime/
    └── <Module>/          # One CE_Tests<Module> executable per module
```

What each folder covers is in its own README:

| Tests | Cover |
|-------|-------|
| [`Runtime/Async`](Runtime/Async/README.md) | [`CE_Async`](../Source/Runtime/Async/README.md) |
| [`Runtime/Core`](Runtime/Core/README.md) | [`CE_Core`](../Source/Runtime/Core/README.md) |
| [`Runtime/Define`](Runtime/Define/README.md) | [`CE_Define`](../Source/Runtime/Define/README.md) |
| [`Runtime/Events`](Runtime/Events/README.md) | [`CE_Events`](../Source/Runtime/Events/README.md) |
| [`Runtime/IO`](Runtime/IO/README.md) | [`CE_IO`](../Source/Runtime/IO/README.md) |
| [`Runtime/Native`](Runtime/Native/README.md) | [`CE_Native`](../Source/Runtime/Native/README.md) |
| [`Runtime/RHI`](Runtime/RHI/README.md) | [`CE_RHI`](../Source/Runtime/RHI/README.md) |
| [`Runtime/Tools`](Runtime/Tools/README.md) | [`CE_Tools`](../Source/Runtime/Tools/README.md) |
| [`Runtime/Types`](Runtime/Types/README.md) | [`CE_Types`](../Source/Runtime/Types/README.md) |
| [`Runtime/Utility`](Runtime/Utility/README.md) | [`CE_Utility`](../Source/Runtime/Utility/README.md) |
| [`CMake`](CMake/README.md) | the engine's CMake |
| [`Programs/ShaderCompiler`](Programs/ShaderCompiler/README.md) | [`CE_ShaderCompiler`](../Source/Programs/ShaderCompiler/README.md) |
| [`Programs/TextureCompiler`](Programs/TextureCompiler/README.md) | [`CE_TextureCompiler`](../Source/Programs/TextureCompiler/README.md) |

## Running the tests

With the presets, from the source folder:

```bash
ctest --preset test-preset-clang-multi -C Debug             # every test
ctest --preset test-preset-clang-multi -C Debug -L Core     # one module
ctest --preset test-preset-clang-multi -C Debug --rerun-failed
```

From a build folder (for example `.exclude/build/clang`), `-C <config>` is mandatory:

```bash
cd .exclude/build/clang
ctest -C Debug --output-on-failure
ctest -C Debug -L Engine --output-on-failure     # engine tests only
cmake --build . --target RunEngineTests          # the same, as a target
```

One label per module:

```bash
ctest -C Debug -L Async    --output-on-failure
ctest -C Debug -L Core     --output-on-failure
ctest -C Debug -L Define   --output-on-failure
ctest -C Debug -L Events   --output-on-failure
ctest -C Debug -L IO       --output-on-failure
ctest -C Debug -L Native   --output-on-failure
ctest -C Debug -L RHI      --output-on-failure
ctest -C Debug -L Tools    --output-on-failure
ctest -C Debug -L Types    --output-on-failure
ctest -C Debug -L Utility  --output-on-failure
ctest -C Debug -L CMake    --output-on-failure   # the engine's CMake functions
ctest -C Debug -L ShaderCompiler --output-on-failure
ctest -C Debug -L TextureCompiler --output-on-failure
```

### A single test case

The executables live in the build folder, in `Out/<config>/Tests/`, and accept GoogleTest's filters:

```bash
./.exclude/build/clang/Out/Debug/Tests/CE_TestsCore --gtest_filter='InputTest.*'
```

## Executables and labels

| Executable         | CTest test    | Label              |
|--------------------|---------------|--------------------|
| `CE_TestsAsync`    | `AsyncTests`  | `Engine;Async`     |
| `CE_TestsCore`     | `CoreTests`   | `Engine;Core`      |
| `CE_TestsDefine`   | `DefineTests` | `Engine;Define`    |
| `CE_TestsEvents`   | `EventsTests` | `Engine;Events`    |
| `CE_TestsIO`       | `IOTests`     | `Engine;IO`        |
| `CE_TestsNative`   | `NativeTests` (Apple only) | `Engine;Native` |
| `CE_TestsRHI`      | `RHITests`    | `Engine;RHI`       |
| `CE_TestsTools`    | `ToolsTests`  | `Engine;Tools`     |
| `CE_TestsTypes`    | `TypesTests`  | `Engine;Types`     |
| `CE_TestsUtility`  | `UtilityTests`| `Engine;Utility`   |
| `cmake -P`         | `CMakeRuntimeTests`, `CMakeApplicationTests` | `Engine;CMake` |
| `CE_ShaderCompiler`| `ShaderCompilerTests` | `Engine;ShaderCompiler` |
| `CE_TextureCompiler`| `TextureCompilerTests` | `Engine;TextureCompiler` |

## What is tested (and what is not)

The tests are **headless**: none of them opens a window, initialises GLFW or creates a Metal device, so they run with
no display too. What each module's tests cover is in its folder's README (table above).

What needs a real window or GPU has no automated test: `GlfwWindow`, `CocoaWindow`, `Application`, the platforms
(`GlfwPlatform`, `CocoaPlatform`), the devices and swapchains (`OpenGlGraphicDevice`, `MetalGraphicDevice`,
`OpenGlSwapchain`, `MetalSwapchain`), running the shaders on the GPU and the concrete ImGui layers. The *logical* parts
of those paths (key code conversion, event creation and routing, state handling) are tested through the hubs and the
Types/Native modules.

## Adding tests

1. Create the test file in `Engine/Tests/Runtime/<Module>/src/...`, mirroring the path of the source it tests.
2. Add it to the `SOURCES` list of the module's `CMakeLists.txt`.
3. For a new module, write its `CMakeLists.txt`:

```cmake
set(SOURCES
	src/MyModuleTests.cpp
)

add_executable(CE_TestsMyModule ${SOURCES})

target_link_libraries(CE_TestsMyModule PRIVATE
	CE_Config
	CE_TestConfig
	CE_MyModule
	GTest::gtest_main
)

add_test(NAME MyModuleTests
	COMMAND CE_TestsMyModule
	WORKING_DIRECTORY $<TARGET_FILE_DIR:CE_TestsMyModule>
)

set_tests_properties(MyModuleTests PROPERTIES
	LABELS "Engine;MyModule"
)

# Out/<config>/Tests/, and the module libraries found on every platform
ce_set_output_subdirectory(CE_TestsMyModule Tests)
ce_enable_dll_bootstrap(CE_TestsMyModule)
ce_set_dll_search_rpath(CE_TestsMyModule "../DLL")
ce_embed_apple_modules_beside(CE_TestsMyModule Tests)
```

4. Add the folder in `Engine/Tests/CMakeLists.txt`: `add_subdirectory(Runtime/MyModule)` (inside `if (APPLE)` when, as
   for Native, every test is Apple-only).

### Adding a CMake test

See [CMake/README.md](CMake/README.md#adding-a-test): one `<Name>Tests.cmake` file is enough, with no `CMakeLists.txt`
to touch.

---

← [Main README](../../README.md)

<br><br>
