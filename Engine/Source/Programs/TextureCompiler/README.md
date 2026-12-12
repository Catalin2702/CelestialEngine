# CE_TextureCompiler

The texture compiler. It runs during the build and is linked into no application.

Every image (PNG, JPEG, TGA, BMP, in any case) in an application's `ce_configure_application(... CONTENT <dir>)` is
baked: the build runs the program once per image and writes a KTX 2.0 file to `<build>/<app dir>/<target>BakedContent/<path>.ktx2`,
shipped at the image's own path with the extension changed - `Models/Rock/Albedo.png` becomes
`resources://Models/Rock/Albedo.ktx2` - in place of the image. An `<image>.texture.json` next to the image chooses how:
`{ "bake": false }` ships the image as it is, `{ "colorSpace": "linear" }` passes `--color-space linear` (both members
optional; defaults: baked, `srgb`; schema in `Engine/CMake/schemas/texture-settings.schema.json`). The settings file is
never shipped, and editing it re-runs the configure step and re-bakes that texture.
`Core::BakedTexture::Parse` reads it back at run time.

With `TEXTURE_FORMATS astc` (or `bc7`, or both) in the same call, each image is baked once more per format, into a
GPU-ready copy beside the first: `Models/Rock/Albedo.astc.ktx2`. `Core::BakedTextureLayout` reads only its head, and the
GPU loads the levels from the file itself.

```bash
CE_TextureCompiler --input <image.png> --output <texture.ktx2> [--color-space srgb|linear] [--encoding uastc|raw|astc|bc7]
```

| Option | Meaning |
|--------|---------|
| `--input` | PNG, JPEG, TGA or BMP, decoded to RGBA8 by stb_image. |
| `--output` | The `.ktx2` file. Its folders are created; an existing file is replaced. |
| `--color-space` | `srgb` (default): color, averaged in linear light, sRGB transfer function in the file. `linear`: data (normals, masks), averaged as plain numbers. |
| `--encoding` | `uastc` (default): every level encoded to UASTC (libktx's Basis encoder, level 2 of 0-4, no RDO), then compressed with zstd (level 18); the header's `vkFormat` is `VK_FORMAT_UNDEFINED` (0), the color space is in the data format descriptor. `raw`: the RGBA8 levels as they are, `VK_FORMAT_R8G8B8A8_SRGB` (43) or `VK_FORMAT_R8G8B8A8_UNORM` (37), no supercompression. `astc`, `bc7`: GPU-ready - the same UASTC blocks, transcoded here by libktx to ASTC 4x4 (`VK_FORMAT_ASTC_4x4_SRGB_BLOCK` 158, `_UNORM_` 157) or BC7 (`VK_FORMAT_BC7_SRGB_BLOCK` 146, `_UNORM_` 145), no supercompression: a loader has nothing to inflate or transcode. |

What the file holds: one 2D image, the whole mip chain down to 1x1, orientation `rd` (first row at the top, as in the
engine). UASTC is a GPU-agnostic block format, 16 bytes per 4x4 block: at load time `Core::BakedTexture` inflates the
zstd levels and transcodes the blocks to what the device samples (ASTC 4x4, else BC7, else BC3, else RGBA8) - no image
decoding, no mip computed. The Sandbox's 1024x1024 logo: a 2.2 MB PNG, 5.6 MB raw, 598 KB as UASTC + zstd, 1.4 MB once transcoded
to ASTC, BC7 or BC3 (1 byte per texel, 4 times less than RGBA8) - which is also the size of its `.astc.ktx2` on disk: a
GPU-ready copy trades disk space for work at load time.

A failure prints `<file>: error: <reason>` on stderr and exits with 1, so the build stops at that texture; a wrong
command line - an unknown option, or an unknown `--encoding` or `--color-space` value - prints the usage and exits with 1.

## Contents

- `MipChain`: `LoadSourceImage` (stb_image) and `BuildMipChain`. Every level is resized from level 0 itself with
  stb_image_resize2 (Mitchell filter, alpha-weighted, clamped edges), never from the level above it. The levels are
  therefore independent and are computed in parallel on `std::jthread`, one per core (`threadCount` 0) and never more
  than there are levels; an error is reported for the first failing level in level order.
- `Ktx2Writer`: `WriteKtx2`, the chain to a KTX 2.0 file with libktx, encoded as `Encoding` says: `Uastc`, `Raw`, or
  `Astc` / `Bc7` (UASTC first, then `ktxTexture2_TranscodeBasis` in place of zstd).
- `ColorSpace`: the tool's own copy of `Types::ColorSpace`, since it links no engine dylib.

## Dependencies

PRIVATE `CE_Config`, `CE_Vars` (not `CE_Types`: a build program loads no dylib), stb, libktx (`CE_Vendor_Ktx`, static,
restricted to this target with `ce_restrict_link`) and `Threads::Threads`. The executable lands in
`<build>/Out/<config>/Programs/`. A texture is baked again when its image or the compiler changes.

---

← [Main README](../../../../README.md) · [Program tests](../../../Tests/Programs/TextureCompiler/README.md)

<br><br>
