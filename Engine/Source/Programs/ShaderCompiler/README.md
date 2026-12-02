# CE_ShaderCompiler

The shader compiler. It runs during the build and is linked into no application.

Every shader is written once, in Vulkan-style GLSL `#version 450` ([CE_Shaders](../../../Shaders/README.md)). For each
source the program writes, under `<build>/Engine/Shaders/Generated/`:

| Output | Contents |
|--------|----------|
| `SPIRV/<Name>.spv` | SPIR-V 1.0 with names kept: the common intermediate, what a Vulkan backend would load. |
| `Metal/<Name>.metal` | MSL 4.1. The entry point is `<camelName>Main` and every resource's Metal index equals its binding. |
| `OpenGL/<Name>.glsl` | GLSL 4.10 with no `binding` qualifiers: OpenGL on macOS has no 420pack, so it binds blocks and samplers by name. |
| `Reflection/<Name>.reflect` | One line per stage input and output, uniform block and sampled image. `CE_TestsRHI` reads it. |

## Contents

- `SpirvCompiler`: GLSL to SPIR-V, with glslang.
- `CrossCompiler`: SPIR-V to MSL and GLSL 4.10, with SPIRV-Cross. Its MSL version must match `-std=metal4.1` in
  `Engine/Shaders/CMakeLists.txt`.
- `Reflection`: the reflection file.
- `ShaderStage`: the stage, from the file extension (`.vert`, `.frag`).

## Dependencies

PRIVATE `CE_Config`, `CE_Vars` (not `CE_Types`: a build program loads no dylib), glslang and SPIRV-Cross. Both are
static and restricted to this target with `ce_restrict_link`: a shader compiler belongs to the build, never to an
application. The executable lands in `<build>/Out/<config>/Programs/`.

---

← [Main README](../../../../README.md) · [Program tests](../../../Tests/Programs/ShaderCompiler/README.md)

<br><br>
