# Test di `CE_Types`

Eseguibile `CE_TestsTypes`, test CTest `TypesTests`, label `Engine;Types`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Types
./.exclude/build/clang/Out/Debug/Tests/CE_TestsTypes --gtest_filter='<Suite>.*'
```

Nessuna conversione verso un backend: quelle stanno nell'RHI e in Core, e si testano lì.

| File | Cosa copre |
|------|------------|
| `src/Types/Var/VarsTests.cpp` | `BIT` come costante di compilazione, nelle operazioni sui bit, in un contesto `constexpr`. |
| `src/Types/KeyCode/` | `KeyboardKeyCode` e `MouseButtonCode`: valore intero conservato, nomi, formatter, confronto con il valore grezzo. |
| `src/Types/Window/` | `WindowProps`, `WindowApi` supportate per piattaforma, compatibilità fra API di finestra e API grafica, nomi di `CursorMode`. |
| `src/Types/Render/GraphicsApiTests.cpp` | Le API supportate per piattaforma; `IsGraphicsApiCompiled` uguale alla selezione della build; il default è compilato e supportato. |
| `src/Types/Render/PixelFormatTests.cpp` | Formati depth e stencil, byte per pixel; i gemelli sRGB: `IsSrgb`, `WithSrgb` (tiene l'ordine dei canali, lascia stare float, depth e `None`), `WithoutSrgb` (il suo inverso, stessa dimensione). |
| `src/Types/Render/ColorTests.cpp` | La curva sRGB: estremi fissi, 0.5 ↔ 0.214 / 0.735, tratto lineare vicino al nero, continuità ai raccordi. Ogni byte 0-255 sopravvive a decodifica e codifica, l'alpha resta intatto. I nomi di `ColorSpace`. |
| `src/Types/Render/BlendFactorTests.cpp` | Un fattore di destinazione non valido (`SrcAlphaSaturated`), i nomi. |
| `src/Types/Render/ShaderTests.cpp` | Gli stadi degli shader supportati da ogni API, i nomi. |
| `src/Types/Build/BuildTests.cpp` | La configurazione corrente coincide con la macro della build. |

---

← [Tutti i test](../../README.md) · [Modulo `CE_Types`](../../../Source/Runtime/Types/README.md)
