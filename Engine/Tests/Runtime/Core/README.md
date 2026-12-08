# `CE_Core` tests

Executable `CE_TestsCore`, CTest test `CoreTests`, label `Engine;Core`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Core
./.exclude/build/clang/Out/Debug/Tests/CE_TestsCore --gtest_filter='<Suite>.*'
```

No test opens a window, initialises GLFW or creates a Metal device. What depends on a window is tested through the hubs
and their events; the renderer on a fake device.

| File | What it covers |
|------|----------------|
| `src/Core/CoreHeadersTests.cpp` | The umbrellas expose every sub-module; the windows are RHI surfaces (`RHI::I_Surface`). |
| `src/Core/VersionTests.cpp` | The engine version is `MAJOR.MINOR.PATCH`. |
| `src/Core/CMD/` | Parsing the window options (long and short forms, an unknown option skipped with its value, `--title` ignored). `InitFromCommandLine` rejects a graphics API that is not compiled in, or an invalid value, and stores nothing in `Config`. |
| `src/Core/Config/ConfigTests.cpp` | `Config`: `GetWindowProps` returns a copy, `UpdateWindowProps` changes in place; across threads no increment is lost and a read never sees half-written properties. |
| `src/Core/Hub/Events/` | Translating events into `CE_Events` (`GlfwEventHubDispatcher`, `CocoaEventHubDispatcher`) and the GLFW and Cocoa key code tables. |
| `src/Core/Input/` | The input state, driven by the hub's events rather than by polling the OS; `KeyShortcut`. |
| `src/Core/Layers/` | A layer's lifecycle and `LayerStack` (layers before overlays, shared ownership, removal); key conversion to ImGui; the bridge to ImGui's Metal backend, only that its functions exist and link. |
| `src/Core/Render/Camera/` | `FreeCameraController` (cursor capture, movement, release in `OnDetach`) and `MouseLook` (clamped pitch, level horizon). |
| `src/Core/Render/Renderer/ForwardRendererTests.cpp` | `ForwardRenderer` on a fake device and swapchain: the scene target is the sRGB twin of the swapchain's format; a command's texture and sampler go to `BASE_COLOR_TEXTURE_SLOT`, and a command with no texture binds nothing; `BeginFrame` submits the upload queue once per frame (a `FakeUploadQueue`), also when the swapchain cannot prepare the frame. |
| `src/Core/Render/Renderer/RenderStatsTests.cpp` | `RenderStats`' counters. |
| `src/Core/Render/Texture/ImageTests.cpp` | `Image::Load` through the file system: a PNG on a temporary mount becomes RGBA8, top row first; the colour space picks the format (`RGBA8UnormSrgb` or `RGBA8Unorm`) and leaves the bytes alone; a file that is not an image, a missing file or an unknown mount give `nullopt`. `Image::Decode` on bytes in memory gives the same image as `Load`; empty bytes, or bytes that are not an image, give `nullopt`. |
| `src/Core/Render/Texture/BakedTextureTests.cpp` | `BakedTexture::Parse` on a KTX 2.0 file built in memory as libktx writes it: the header (size, levels, sRGB or linear format), the levels reordered level 0 first, rectangles and a single level. Refused, with `nullopt`: a wrong identifier, a file shorter than the header, supercompression, an unknown format, 0 or too many levels, an array, cube or 3D texture, a level index cut short, a level outside the file, an offset that overflows, a level of the wrong length. |

`src/TestEventHub.hpp` is a fake hub, shared by the tests that need events.

**Not covered:** `Application`, `GlfwWindow`, `CocoaWindow`, the platforms (`GlfwPlatform`, `CocoaPlatform`) and the
concrete ImGui layers. They need a real window or GPU.

---

← [All tests](../../README.md) · [`CE_Core` module](../../../Source/Runtime/Core/README.md)

<br><br>
