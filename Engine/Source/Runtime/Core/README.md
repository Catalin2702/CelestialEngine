# CE_Core

The module that holds the application together: the `Application` and its loop, the platform and the window, input,
layers, ImGui and the renderer built on the RHI. It is the only module that uses ImGui.

Umbrella: `<CelestialEngine/Core/Core.hpp>`, plus one per sub-module (`Core/Render/Render.hpp`, `Core/Layers/Layers.hpp`, ...).

## Contents

| Folder | What it holds |
|--------|---------------|
| `Application/` | `Application`, the only one whatever the platform; `I_ApplicationClient`, which every executable implements and returns from `CE::CreateApplicationClient()`; `ApplicationSpecification`. |
| `CMD/`, `Config/` | `InitFromCommandLine` (window options: `-g`, `-wa`, `-w`, `-h`), `ValidateWindowProps`, and the thread-safe `Config`. |
| `Window/` | `I_Window` and its implementations `GlfwWindow` (`Platforms/Common/Glfw`) and `CocoaWindow` (`Platforms/Mac/Cocoa`); `MacMenuBar`. The windows implement `RHI::I_Surface`. On macOS, with VSync on, `GlfwWindow` keeps the OpenGL context's swap interval at 0 and paces `SwapBuffers` itself: it waits for the next refresh of a `Native::ViewDisplayLink` on its view (created on the first VSync request, paused when VSync goes off) and presents a quarter of the way into the interval (`_presentSlot`). The context's own VSync released every swap right at the refresh and lost one frame in three on a 120 Hz display. |
| `RunLoop/` | `I_RunLoop`, `PacedRunLoop`. |
| `Hub/` | The event hubs: they turn GLFW's and Cocoa's events into `CE_Events` (with the key code tables). |
| `Input/` | `Input`, `InputState`, `KeyShortcut`: the input state, updated by the hub's events. |
| `Layers/` | `I_Layer`, `LayerStack`, `SceneLayer` (the camera), the ImGui layer and its helpers (`ImGuiKeyFromKeyboard`, ...), the bridge to ImGui's Metal backend. |
| `Render/` | Cameras (rig, projections, controllers such as `FreeCameraController` and `MouseLook`), `I_Renderer` / `ForwardRenderer`, `DrawCommand`, `RenderStats`, `Image` (`Load` from the file system, `Decode` from bytes in memory; the color space is always explicit), `BakedTexture` (`Parse`: a KTX 2.0 file written by `CE_TextureCompiler`, read with libktx, a UASTC file inflated and transcoded to the format given - safe on several workers at once -, a raw RGBA8 one copied; every level level 0 first, ready for `MipSource::InitialData`; anything else is refused and logged. `ChooseTranscodeFormat(device)`: ASTC 4x4, else BC7, else BC3, else RGBA8, asked on the thread that owns the device; `ChooseGpuReadyFormat(device)`: ASTC, else BC7, when the device's upload queue loads files, nothing otherwise; `GetGpuReadyPath(path, format)`: `Logo.ktx2` -> `Logo.astc.ktx2`, the name `TEXTURE_FORMATS` bakes the copy under), `BakedTextureLayout` (`Read`: size, format and each level's offset, from the first `HeadSize` bytes of a GPU-ready file - no UASTC, no supercompression -, what `UploadTextureFromFile` needs). |

## How an application uses it

An application does not write `main()` (see [Launch](../../Launch/README.md)): it implements `I_ApplicationClient`, and
the engine calls it at fixed points.

- `GetSpecification()`: in the `Application` constructor, before the window and the renderer exist.
- `OnInit(app)`: window and renderer are ready. Push the layers here. Right after it (and the ImGui layer) the
  `Application` saves the device's pipeline cache (`RHI::I_PipelineCache::Save`), so the pipelines built at startup are
  kept even by a run that never reaches `End()`; `End()` saves it again for the ones built later.
- `OnUpdate(app, dt)`: every `Tick`, after the `MainThreadQueue` has been drained and before the layers. The safe place
  to push or pop layers.
- `OnShutdown(app)`: in `End()`, with the hub and the renderer still alive.

Layers draw the scene in `OnRenderScene(I_Renderer&)` and the UI in `OnRender()`, inside the ImGui frame.

The `Application` also owns the asynchronous machinery: `GetMainThreadQueue()`, `GetJobSystem()` (compute: as many
workers as cores minus one, at least one) and `GetFileReader()` (`IO::AsyncFileReader`, with two threads of its own).

## Dependencies

PUBLIC `CE_Config`, `CE_Define`, `CE_Events`, `CE_Native`, `CE_RHI`, `CE_Tools`, `CE_Types`, `CE_Utility`,
`CE_Vendor_ImGui`. PRIVATE `CE_Async`, `CE_IO`, stb, and the third parties of every compiled backend (GLFW, glad,
ImGui's backends). Applications get Async and IO from `CE_Engine`.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/Core/README.md)

<br><br>
