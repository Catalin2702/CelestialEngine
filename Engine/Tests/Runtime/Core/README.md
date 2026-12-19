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
| `src/Core/Render/Renderer/ForwardRendererTests.cpp` | `ForwardRenderer` on a fake device and swapchain: the scene target is the sRGB twin of the swapchain's format; a command's texture and sampler go to `BASE_COLOR_TEXTURE_SLOT`, and a command with no texture binds nothing; `BeginFrame` submits the upload queue once per frame (a `FakeUploadQueue`), also when the swapchain cannot prepare the frame; without a composite pipeline (its shaders missing) the constructor throws, which ends the application at startup. The fake device samples every format (`SupportsTextureFormat`) and has a `RHI::NullPipelineCache`; the fake queue loads no files. |
| `src/Core/Render/Renderer/RenderStatsTests.cpp` | `RenderStats`' counters. |
| `src/Core/Render/Texture/ImageTests.cpp` | `Image::Load` through the file system: a PNG on a temporary mount becomes RGBA8, top row first; the colour space picks the format (`RGBA8UnormSrgb` or `RGBA8Unorm`) and leaves the bytes alone; a file that is not an image, a missing file or an unknown mount give `nullopt`. `Image::Decode` on bytes in memory gives the same image as `Load`; empty bytes, or bytes that are not an image, give `nullopt`. |
| `src/Core/Render/Texture/BakedTextureTests.cpp` | `BakedTexture::Parse` on real files: `data/BakedTexture/Gradient.png` (8x8, color along a line, alpha 255 at the top and 128 at the bottom) is baked by `CE_TextureCompiler` at build time into `UastcSrgb`, `UastcLinear`, `RawSrgb`, `RawLinear`, `AstcSrgb`, `AstcLinear` and `Bc7Srgb` `.ktx2` (`CE_TEST_BAKED_TEXTURE_DIR`, rebaked when the tool or the image changes). 8 threads transcoding at once (the transcoder's tables filled once); UASTC sRGB to ASTC sRGB, BC7 sRGB and BC3 sRGB, linear to BC7 Unorm, an sRGB target taken as its twin (the file decides the curve), UASTC to RGBA8 within 4 of the raw source with the alpha kept, an unsupported target refused; raw files copied whatever the target, level 0 first; not a KTX 2 file, or cut short, refused. A GPU-ready copy holds the texels the load-time transcode gives. `ChooseTranscodeFormat` on a fake device (with a `RHI::NullPipelineCache`, never reached): ASTC, else BC7, else BC3, else RGBA8, asked in that order. `ChooseGpuReadyFormat`: nothing without file uploads, else what the device samples. `GetGpuReadyPath`: the format before the extension, empty when no copy exists. `BakedTextureLayout::Read`: every level's offset and size in an ASTC copy, a raw file as RGBA8; a UASTC file, a broken head and a level of the wrong size refused. |

`src/TestEventHub.hpp` is a fake hub, shared by the tests that need events.

**Not covered:** `Application`, `GlfwWindow`, `CocoaWindow`, the platforms (`GlfwPlatform`, `CocoaPlatform`) and the
concrete ImGui layers. They need a real window or GPU.

---

← [All tests](../../README.md) · [`CE_Core` module](../../../Source/Runtime/Core/README.md)

<br><br>
