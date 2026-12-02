# `CE_ShaderCompiler` tests

CTest test `ShaderCompilerTests`, label `Engine;ShaderCompiler`. `ShaderCompilerTests.cmake` is a `cmake -P` script that
runs `CE_ShaderCompiler` the way the build runs it and reports each case.

```bash
ctest --preset test-preset-clang-multi -C Debug -L ShaderCompiler -V
```

| Case | Test shader (`data/`) | Expected |
|------|-----------------------|----------|
| valid shader | `Valid.vert` | Every output is written: SPIR-V, MSL, GLSL and reflection. |
| shader with an error | `Broken.frag` | The program fails and the message points at `file:line`. |
| unknown stage | `Unknown.comp` | The program refuses the extension. |

What the real shaders produce (slots, entry points, GLSL version) is checked by `CE_TestsRHI`, in
`ShaderReflectionTests`.

---

← [All tests](../../README.md) · [`CE_ShaderCompiler` program](../../../Source/Programs/ShaderCompiler/README.md)

<br><br>
