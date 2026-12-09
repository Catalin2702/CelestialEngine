# `CE_TextureCompiler` tests

CTest test `TextureCompilerTests`, label `Engine;TextureCompiler`. `TextureCompilerTests.cmake` is a `cmake -P` script
that runs `CE_TextureCompiler` the way the build runs it and reports each case.

```bash
ctest --preset test-preset-clang-multi -C Debug -L TextureCompiler -V
```

| Case | Input (`data/`) | Expected |
|------|-----------------|----------|
| `UastcSrgb` | `Valid.png` (5x3, RGBA), the defaults | The file is written, in a folder that did not exist. The header holds `VK_FORMAT_UNDEFINED` (0, UASTC until transcoded), 5x3, three levels (5x3, 2x1, 1x1), zstd supercompression (2). |
| `UastcLinear` | `Valid.png` with `--color-space linear` | The same header: only the data format descriptor's transfer function differs. |
| `RawSrgb` | `Valid.png` with `--encoding raw` | `VK_FORMAT_R8G8B8A8_SRGB` (43), the same chain, no supercompression. |
| `RawLinear` | `Valid.png` with `--encoding raw --color-space linear` | `VK_FORMAT_R8G8B8A8_UNORM` (37). |
| `BrokenImage` | `Broken.png` (a text file) | Exit code other than 0, a `Broken.png: error:` line and no output file. |
| `MissingOutput` | no `--output` | Exit code other than 0 and the usage. |
| `UnknownEncoding` | `--encoding bc7` | Exit code other than 0 and the usage: an unknown encoding is not taken as the default. |

A 5x3 image checks a chain that is neither square nor a power of two. The header is read back byte by byte, field by
field, as `Core::BakedTexture` reads it; `BakedTextureTests` in `CE_TestsCore` covers the reader itself.

---

← [All tests](../../README.md) · [`CE_TextureCompiler` program](../../../Source/Programs/TextureCompiler/README.md)

<br><br>
