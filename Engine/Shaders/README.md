# Shaders

I sorgenti degli shader dell'engine e la loro build.

## Sorgenti

In `src/source/`, GLSL `#version 450` stile Vulkan:

- `location` esplicita su ogni ingresso e uscita;
- `set = 0, binding = N` su ogni risorsa, con `N` uguale allo slot dell'engine in
  `CelestialEngine/Types/Render/ShaderConstants.hpp`.

| Shader | Uso |
|--------|-----|
| `Vertex.vert`, `Fragment.frag` | Geometria colorata. |
| `TexturedVertex.vert`, `TexturedFragment.frag` | Geometria con texture (`baseColorTexture` a `BASE_COLOR_TEXTURE_SLOT`). |
| `CompositeVertex.vert`, `CompositeFragment.frag` | Copia la scena, lineare in un target sRGB, nella swapchain, codificandola una volta sola (`LinearToSrgb`). |

## Build

`CE_ShaderCompiler` traduce ogni sorgente in SPIR-V, MSL e GLSL 4.10, più un file di riflessione (vedi il suo
[README](../Source/Programs/ShaderCompiler/README.md)). Poi:

- **Metal**: `.metal` → `.air` → `Main.metallib`, con `xcrun metal -std=metal4.1 -mmacosx-version-min=<macOS minimo>`.
  Serve la Metal Toolchain di Xcode, solo per compilare.
- **OpenGL**: i `.glsl` vengono copiati così come sono.

Vengono costruiti solo i backend selezionati da `CE_RENDER_BACKENDS`. `ce_configure_application` mette `Main.metallib`
in `Contents/Resources/Engine/Shaders/Metal/` e il GLSL in `.../Shaders/OpenGL/`, letti a run time da `engine://`.

Variabili di cache esportate: `CE_SHADERS_GENERATED_DIR`, `CE_SHADERS_REFLECTION_DIR`, `CE_METAL_SHADERS_LIB_PATH`,
`CE_OPENGL_SHADERS_SOURCES`.

## Regole d'uso

- Le differenze di clip space fra i backend le gestisce la proiezione (`GetClipConvention`), mai il compilatore.
- Oggi gli shader sono solo dell'engine: un'applicazione non può ancora distribuirne di suoi (roadmap del renderer, §6).

---

← [README principale](../../README.md)
