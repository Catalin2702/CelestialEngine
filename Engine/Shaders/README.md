# CE_Shaders

The engine's shader sources and their build. `CE_Shaders` is an `INTERFACE` target that `CE_Engine` links, so every
application gets the shaders of the selected backends.

## Sources

In `src/source/`, Vulkan-style GLSL `#version 450`:

- an explicit `location` on every input and output;
- `set = 0, binding = N` on every resource, with `N` the engine slot in `CelestialEngine/Types/Render/ShaderConstants.hpp`.

| Shader | Use |
|--------|-----|
| `Vertex.vert`, `Fragment.frag` | Coloured geometry. |
| `TexturedVertex.vert`, `TexturedFragment.frag` | Textured geometry (`baseColorTexture` at `BASE_COLOR_TEXTURE_SLOT`). |
| `CompositeVertex.vert`, `CompositeFragment.frag` | Copies the scene, linear in an sRGB target, into the swapchain, encoding it once (`LinearToSrgb`). |

## Build

| Target | What it does |
|--------|--------------|
| `CE_CrossCompiledShaders` | Runs [`CE_ShaderCompiler`](../Source/Programs/ShaderCompiler/README.md) on every source: SPIR-V, MSL, GLSL 4.10 and a reflection file. |
| `CE_MetalShaders` | `.metal` → `.air` → `Main.metallib`, with `xcrun metal -std=metal4.1 -mmacosx-version-min=<minimum macOS>`. Needs Xcode's Metal Toolchain, to build only. |
| `CE_OpenGLShaders` | Copies the generated GLSL as it is. |

Only the backends selected by `CE_RENDER_BACKENDS` are built. `ce_configure_application` puts `Main.metallib` in
`Contents/Resources/Engine/Shaders/Metal/` and the GLSL in `.../Shaders/OpenGL/`, read at run time from `engine://`.

Exported cache variables: `CE_SHADERS_GENERATED_DIR`, `CE_SHADERS_REFLECTION_DIR`, `CE_METAL_SHADERS_LIB_PATH`,
`CE_OPENGL_SHADERS_SOURCES`.

## Usage rules

- Clip-space differences between backends are handled by the projection (`GetClipConvention`), never by the compiler.
- Shaders are engine-only today: an application cannot ship its own yet (renderer roadmap, chapter 10).

---

← [Main README](../../README.md)

<br><br>
