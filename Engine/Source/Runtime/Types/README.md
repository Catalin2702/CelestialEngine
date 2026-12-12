# CE_Types

The engine's vocabulary: integers, maths, key, window and render enums. It depends only on `CE_Config`, `CE_Define` and
glm, and holds nothing that names a window library, a graphics API or ImGui.

## Contents

| Header | What it offers |
|--------|----------------|
| `Types/Var/Vars.hpp` | Integers (`u8` … `u64`, `i8` … `i64`), literals, float comparisons, the `BIT` macro. No glm. It is also the header-only target `CE_Vars`. |
| `Types/Math/Glm.hpp` | The one header that includes glm: the world axes and the `std::formatter`s. |
| `Types/KeyCode/` | `KeyboardKeyCode`, `MouseButtonCode`. |
| `Types/Window/` | `WindowProps`, `CursorMode`, `WindowApi`, and which window API goes with which graphics API. |
| `Types/Render/` | `GraphicsApi` (`IsGraphicsApiCompiled`, `GetDefaultGraphicsApi`), `PixelFormat` (sRGB twins: `IsSrgb`, `WithSrgb`, `WithoutSrgb`; block-compressed BC3, BC7 and ASTC 4x4, with sRGB twins: `IsBlockCompressed`, `GetTexelBlock` - 4x4 and 16 bytes for BC and ASTC, 1x1 and the texel size otherwise), `Color` (`SrgbToLinear`, `LinearToSrgb`, `ColorSpace`), `ShaderConstants` (the slots shared with the shaders), blend, compare, cull, sampling, shader stages. |
| `Types/Build/Build.hpp` | The current configuration (Debug, Release, Dist). |

## Usage rules

- Include the header you need, not the `Types/Types.hpp` umbrella: who wants only integers must not drag glm along.
- glm's configuration (`GLM_FORCE_*`) lives only in `CE_Vendor_Glm`'s `INTERFACE` definitions, never in a `#define`,
  because it must be identical in every translation unit. `Glm.hpp` `#error`s without `CE_GLM_CONFIGURED`.
- Only `CE_Types` may link `CE_Vendor_Glm` (`ce_restrict_link`): everyone else gets glm from here.
- A program that runs during the build (`CE_ShaderCompiler`) links `CE_Vars`, never `CE_Types`.

## Dependencies

PUBLIC `CE_Config`, `CE_Define`, `CE_Vars`, `CE_Vendor_Glm`; PRIVATE `CE_Internal`.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/Types/README.md)

<br><br>
