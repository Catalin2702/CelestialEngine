# Test di `CE_ShaderCompiler`

Test CTest `ShaderCompilerTests`, label `Engine;ShaderCompiler`. `ShaderCompilerTests.cmake` è uno script `cmake -P`
che esegue `CE_ShaderCompiler` come lo esegue la build e riporta l'esito di ogni caso.

```bash
ctest --preset test-preset-clang-multi -C Debug -L ShaderCompiler -V
```

| Caso | Shader di prova (`data/`) | Cosa deve succedere |
|------|---------------------------|---------------------|
| shader valido | `Valid.vert` | Escono tutte le uscite: SPIR-V, MSL, GLSL e riflessione. |
| shader con un errore | `Broken.frag` | Il programma fallisce e il messaggio indica `file:riga`. |
| stadio sconosciuto | `Unknown.comp` | Il programma rifiuta l'estensione. |

Quello che gli shader veri producono (slot, entry point, versione del GLSL) lo controlla `CE_TestsRHI`, in
`ShaderReflectionTests`.

---

← [Tutti i test](../../README.md) · [Programma `CE_ShaderCompiler`](../../../Source/Programs/ShaderCompiler/README.md)
