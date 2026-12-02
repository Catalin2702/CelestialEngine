# CE_RHI

Render Hardware Interface: l'astrazione sopra le API grafiche, oggi OpenGL e Metal. Sta **sotto** Core e non lo include
mai.

Umbrella: `<CelestialEngine/RHI/RHI.hpp>`, più uno per parte (`RHI/Buffer/Buffer.hpp`, `RHI/Texture/Texture.hpp`, ...).

## Contenuto

Ogni parte ha l'interfaccia e i descrittori nella sua cartella, e le implementazioni in `Platforms/Common/OpenGl` e
`Platforms/Mac/Metal`.

| Cartella | Cosa contiene |
|----------|---------------|
| `Device/` | `I_GraphicDevice`: crea buffer, texture, sampler, shader e pipeline, e inizia i pass. |
| `Swapchain/` | `I_Swapchain`, creata da una `I_Surface`. |
| `Surface/` | `I_Surface`, `I_OpenGlSurface`, `I_MetalSurface`. Le finestre di Core le implementano: così l'RHI non deve conoscere le finestre. |
| `Buffer/` | `I_Buffer`, `I_VertexArray`, `BufferLayout`. |
| `Texture/` | Texture e sampler: `TextureDescriptor` (catena dei mip), `SamplerDescriptor`. |
| `Shader/` | Moduli e libreria degli shader, letti da `engine://Shaders/...`. |
| `Pipeline/` | `PipelineDescriptor` e gli stati della pipeline. |
| `Command/` | `I_CommandEncoder`, `RenderPassDescriptor`, `Viewport`. |
| `Conversion/` | Le conversioni dai tipi dell'engine a quelli del backend (`OpenGlConversion.hpp`, `MetalConversion.hpp`), ognuna compilata solo con il suo backend. |

## Regole d'uso

- Il codice di un backend si protegge con `CE_RENDER_OPENGL` / `CE_RENDER_METAL` e sta in `Platforms/`; fuori da lì non
  si nomina nessun backend.
- Le conversioni verso un backend stanno qui, mai in `CE_Types`.

## Dipendenze

PUBLIC `CE_Config`, `CE_Define`, `CE_Types`, più `CE_Native` e metal-cpp quando Metal è compilato (gli header Metal
contengono tipi di metal-cpp). PRIVATE `CE_Internal`, `CE_IO`, `CE_Tools`, `CE_Utility`, glad.

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/RHI/README.md)
