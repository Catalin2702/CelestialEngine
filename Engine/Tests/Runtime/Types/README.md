# `CE_Types` tests

Executable `CE_TestsTypes`, CTest test `TypesTests`, label `Engine;Types`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Types
./.exclude/build/clang/Out/Debug/Tests/CE_TestsTypes --gtest_filter='<Suite>.*'
```

No conversion to a backend: those live in the RHI and in Core, and are tested there.

| File | What it covers |
|------|----------------|
| `src/Types/Var/VarsTests.cpp` | `BIT` as a compile-time constant, in bitwise operations, in a `constexpr` context. |
| `src/Types/KeyCode/` | `KeyboardKeyCode` and `MouseButtonCode`: integer value kept, names, formatter, comparison with the raw value. |
| `src/Types/Window/` | `WindowProps`, the `WindowApi`s each platform supports, which window API goes with which graphics API, `CursorMode`'s names. |
| `src/Types/Render/GraphicsApiTests.cpp` | The APIs each platform supports; `IsGraphicsApiCompiled` matches the build's selection; the default is compiled and supported. |
| `src/Types/Render/PixelFormatTests.cpp` | Depth and stencil formats, bytes per pixel; the sRGB twins: `IsSrgb`, `WithSrgb` (keeps the channel order, leaves float, depth and `None` alone), `WithoutSrgb` (its inverse, same size), the BC3, BC7 and ASTC 4x4 twins included. `IsBlockCompressed` only for BC and ASTC; `GetTexelBlock` 4x4 / 16 bytes for both, 1x1 of the texel size otherwise, 0 for `None`; `GetBytesPerPixel` 0 for BC and ASTC; the formats' names. |
| `src/Types/Render/ColorTests.cpp` | The sRGB curve: fixed end points, 0.5 ↔ 0.214 / 0.735, linear segment near black, continuity at the joins. Every byte 0-255 survives decoding and encoding, alpha is untouched. `ColorSpace`'s names. |
| `src/Types/Render/BlendFactorTests.cpp` | An invalid destination factor (`SrcAlphaSaturated`), the names. |
| `src/Types/Render/ShaderTests.cpp` | The shader stages each API supports, the names. |
| `src/Types/Build/BuildTests.cpp` | The current configuration matches the build's macro. |

---

← [All tests](../../README.md) · [`CE_Types` module](../../../Source/Runtime/Types/README.md)

<br><br>
