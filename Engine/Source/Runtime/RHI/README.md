# CE_RHI

Render Hardware Interface: the abstraction over the graphics APIs, OpenGL and Metal today. It sits **below** Core and
never includes it.

Umbrella: `<CelestialEngine/RHI/RHI.hpp>`, plus one per part (`RHI/Buffer/Buffer.hpp`, `RHI/Texture/Texture.hpp`, ...).

## Contents

Each part keeps its interface and descriptors in its folder, and the implementations in `Platforms/Common/OpenGl` and
`Platforms/Mac/Metal`.

| Folder | What it holds |
|--------|---------------|
| `Device/` | `I_GraphicDevice`: creates buffers, textures, samplers, shaders and pipelines, begins the passes, and owns the upload queue (`GetUploadQueue()`). |
| `Swapchain/` | `I_Swapchain`, made from an `I_Surface`. |
| `Surface/` | `I_Surface`, `I_OpenGlSurface`, `I_MetalSurface`. Core's windows implement them, so the RHI never needs to know the windows. |
| `Buffer/` | `I_Buffer`, `I_VertexArray`, `BufferLayout`. |
| `Texture/` | Textures and samplers: `TextureDescriptor` (mip chain), `SamplerDescriptor`. |
| `Upload/` | `I_UploadQueue`, `UploadTicket`, `TextureUpload`: textures filled without waiting for the copy (see below). |
| `Shader/` | Shader modules and library, read from `engine://Shaders/...`. |
| `Pipeline/` | `PipelineDescriptor` and the pipeline states. |
| `Command/` | `I_CommandEncoder`, `RenderPassDescriptor`, `Viewport`. |
| `Conversion/` | The conversions from the engine's types to the backend's (`OpenGlConversion.hpp`, `MetalConversion.hpp`), each compiled only with its backend. |

## Upload queue

`I_GraphicDevice::GetUploadQueue()` returns the device's one queue. `UploadTexture(descriptor)` returns a
`TextureUpload`: the texture, usable as an object at once, and an `UploadTicket`, a value on the queue's timeline.
`IsComplete(ticket)` never blocks; sample the texture only once it returns true. `ForwardRenderer::BeginFrame` calls
`Submit()` once per frame, so everything uploaded during a frame reaches the GPU as one batch.

- **Metal** (`MetalUploadQueue`): a private texture, a shared staging buffer, a blit copy (and the mip chain) on a
  `MTL::CommandQueue` of its own, so a large upload never holds a frame behind it. Each batch ends by signalling a
  `MTL::SharedEvent` to the batch's value; a ticket is complete once the event has reached it. The destructor submits
  the open batch and waits for the last one.
- **OpenGL** (`OpenGlUploadQueue`): the CPU fallback. One context, one thread: the texture is created with its texels
  on the spot, every ticket is complete when handed out, `Submit` does nothing.

The descriptor's initial data is copied before `UploadTexture` returns; an upload without initial data throws.

## Usage rules

- Backend code is guarded by `CE_RENDER_OPENGL` / `CE_RENDER_METAL` and lives in `Platforms/`; no backend is named
  outside it.
- Conversions to a backend live here, never in `CE_Types`.

## Dependencies

PUBLIC `CE_Config`, `CE_Define`, `CE_Types`, plus `CE_Native` and metal-cpp when Metal is compiled in (the Metal headers
hold metal-cpp types). PRIVATE `CE_Internal`, `CE_IO`, `CE_Tools`, `CE_Utility`, glad.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/RHI/README.md)

<br><br>
