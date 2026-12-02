# CE_RHI

Render Hardware Interface: the abstraction over the graphics APIs, OpenGL and Metal today. It sits **below** Core and
never includes it.

Umbrella: `<CelestialEngine/RHI/RHI.hpp>`, plus one per part (`RHI/Buffer/Buffer.hpp`, `RHI/Texture/Texture.hpp`, ...).

## Contents

Each part keeps its interface and descriptors in its folder, and the implementations in `Platforms/Common/OpenGl` and
`Platforms/Mac/Metal`.

| Folder | What it holds |
|--------|---------------|
| `Device/` | `I_GraphicDevice`: creates buffers, textures, samplers, shaders and pipelines, and begins the passes. |
| `Swapchain/` | `I_Swapchain`, made from an `I_Surface`. |
| `Surface/` | `I_Surface`, `I_OpenGlSurface`, `I_MetalSurface`. Core's windows implement them, so the RHI never needs to know the windows. |
| `Buffer/` | `I_Buffer`, `I_VertexArray`, `BufferLayout`. |
| `Texture/` | Textures and samplers: `TextureDescriptor` (mip chain), `SamplerDescriptor`. |
| `Shader/` | Shader modules and library, read from `engine://Shaders/...`. |
| `Pipeline/` | `PipelineDescriptor` and the pipeline states. |
| `Command/` | `I_CommandEncoder`, `RenderPassDescriptor`, `Viewport`. |
| `Conversion/` | The conversions from the engine's types to the backend's (`OpenGlConversion.hpp`, `MetalConversion.hpp`), each compiled only with its backend. |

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
