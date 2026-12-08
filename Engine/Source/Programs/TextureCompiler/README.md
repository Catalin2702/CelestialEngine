# CE_TextureCompiler

The texture compiler. It runs during the build and is linked into no application.

An application lists its source images with `ce_configure_application(... TEXTURES <dir>)`. The build runs the program
once per image and writes a KTX 2.0 file to `<build>/<app dir>/<target>Textures/Textures/<path>.ktx2`, which is shipped
as `Resources/Content/Textures/<path>.ktx2` (`resources://Textures/<path>.ktx2`), in place of the image.
`Core::BakedTexture::Parse` reads it back at run time.

```bash
CE_TextureCompiler --input <image.png> --output <texture.ktx2> [--color-space srgb|linear]
```

| Option | Meaning |
|--------|---------|
| `--input` | PNG, JPEG, TGA or BMP, decoded to RGBA8 by stb_image. |
| `--output` | The `.ktx2` file. Its folders are created; an existing file is replaced. |
| `--color-space` | `srgb` (default): colour, written as `VK_FORMAT_R8G8B8A8_SRGB` and averaged in linear light. `linear`: data (normals, masks), written as `VK_FORMAT_R8G8B8A8_UNORM` and averaged as plain numbers. |

What the file holds: one 2D image, the whole mip chain down to 1x1, no supercompression, orientation `rd` (first row
at the top, as in the engine). The engine copies each level into the texture as it is, so nothing is computed when the
texture is loaded.

A failure prints `<file>: error: <reason>` on stderr and exits with 1, so the build stops at that texture; a wrong
command line prints the usage.

## Contents

- `MipChain`: `LoadSourceImage` (stb_image) and `BuildMipChain`. Every level is resized from level 0 itself with
  stb_image_resize2 (Mitchell filter, alpha-weighted, clamped edges), never from the level above it. The levels are
  therefore independent and are computed in parallel on `std::jthread`, one per core (`threadCount` 0) and never more
  than there are levels; an error is reported for the first failing level in level order.
- `Ktx2Writer`: `WriteKtx2`, the chain to a KTX 2.0 file with libktx.
- `ColorSpace`: the tool's own copy of `Types::ColorSpace`, since it links no engine dylib.

## Dependencies

PRIVATE `CE_Config`, `CE_Vars` (not `CE_Types`: a build program loads no dylib), stb, libktx (`CE_Vendor_Ktx`, static,
restricted to this target with `ce_restrict_link`) and `Threads::Threads`. The executable lands in
`<build>/Out/<config>/Programs/`. A texture is baked again when its image or the compiler changes.

---

← [Main README](../../../../README.md) · [Program tests](../../../Tests/Programs/TextureCompiler/README.md)

<br><br>
