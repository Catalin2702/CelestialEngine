# CE_Types

Il vocabolario dell'engine: interi, matematica, enum di tasti, finestre e render. Dipende solo da `CE_Config`,
`CE_Define` e glm, e non contiene niente che nomini una libreria di finestre, un'API grafica o ImGui.

## Contenuto

| Header | Cosa offre |
|--------|------------|
| `Types/Var/Vars.hpp` | Interi (`u8` … `u64`, `i8` … `i64`), letterali, confronti fra float, la macro `BIT`. Niente glm. È anche il target header-only `CE_Vars`. |
| `Types/Math/Glm.hpp` | L'unico header che include glm: gli assi del mondo e i `std::formatter`. |
| `Types/KeyCode/` | `KeyboardKeyCode`, `MouseButtonCode`. |
| `Types/Window/` | `WindowProps`, `CursorMode`, `WindowApi` e la compatibilità fra API di finestra e API grafica. |
| `Types/Render/` | `GraphicsApi` (`IsGraphicsApiCompiled`, `GetDefaultGraphicsApi`), `PixelFormat` (gemelli sRGB: `IsSrgb`, `WithSrgb`, `WithoutSrgb`), `Color` (`SrgbToLinear`, `LinearToSrgb`, `ColorSpace`), `ShaderConstants` (gli slot condivisi con gli shader), blend, compare, cull, campionamento, stadi degli shader. |
| `Types/Build/Build.hpp` | La configurazione corrente (Debug, Release, Dist). |

## Regole d'uso

- Includere l'header che serve, non l'umbrella `Types/Types.hpp`: chi vuole solo gli interi non deve tirarsi dietro glm.
- La configurazione di glm (`GLM_FORCE_*`) sta solo nelle definizioni `INTERFACE` di `CE_Vendor_Glm`, mai in un
  `#define`, perché deve essere identica in ogni unità di traduzione. `Glm.hpp` dà `#error` se manca
  `CE_GLM_CONFIGURED`.
- Solo `CE_Types` può linkare `CE_Vendor_Glm` (`ce_restrict_link`): gli altri ricevono glm da qui.
- Un programma che gira durante la build (`CE_ShaderCompiler`) linka `CE_Vars`, mai `CE_Types`.

## Dipendenze

PUBLIC `CE_Config`, `CE_Define`, `CE_Vars`, `CE_Vendor_Glm`; PRIVATE `CE_Internal`.

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/Types/README.md)
