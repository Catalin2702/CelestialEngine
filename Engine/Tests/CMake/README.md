# Test CMake

Test del codice CMake dell'engine, eseguiti con `cmake -P` senza configurare un progetto. Label `Engine;CMake`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L CMake -V   # -V mostra le righe [ OK ] / [ FAILED ] di ogni file
```

| Cartella | Test CTest | Cosa copre |
|----------|------------|------------|
| `Runtime/` | `CMakeRuntimeTests` | Il CMake che configura l'engine. `RenderBackendsTests`: `CE_RENDER_BACKENDS` risolto in backend, default, finestre derivate e feature vcpkg (maiuscole e minuscole, virgole, duplicati, `All` e `Native` espansi sul posto); nomi sconosciuti, selezione vuota e backend non implementati rifiutati, ognuno con il suo motivo. |
| `Applications/` | `CMakeApplicationTests` | Il CMake con cui si costruiscono app e programmi. `ApplicationContentTests`: `ce_collect_application_content` su una cartella finta (file annidati, ordine, `.DS_Store` e `.git/` esclusi). |
| `Support/` | - | Non sono test: `RunCMakeTests.cmake` è il runner delle suite, `Expect.cmake` contiene i controlli condivisi. |

## Aggiungere un test

Un file `<Nome>Tests.cmake` in `Runtime/` o in `Applications/`: la suite lo trova da sola, senza toccare nessun
`CMakeLists.txt`. Ogni file gira in un suo processo `cmake -P` e riceve `CE_ENGINE_CMAKE_DIR`, `SUPPORT_DIR` e una
`WORK_DIR` vuota tutta sua. Include `${SUPPORT_DIR}/Expect.cmake` per `expect_equal`, `expect_match` e
`run_cmake_script` (per il codice che si ferma con `FATAL_ERROR`, da eseguire in un processo a parte). Un `FATAL_ERROR`
fa fallire il file.

---

← [Tutti i test](../README.md)
