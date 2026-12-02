# Test di `CE_IO`

Eseguibile `CE_TestsIO`, test CTest `IOTests`, label `Engine;IO`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L IO
./.exclude/build/clang/Out/Debug/Tests/CE_TestsIO --gtest_filter='<Suite>.*'
```

I test montano una cartella temporanea con `FileSystem::Mount` e non chiamano mai `Initialize`: monterebbe le cartelle
vere dell'utente (`~/Library/Application Support`, `~/Library/Caches`).

| File | Cosa copre |
|------|------------|
| `src/IOHeadersTests.cpp` | L'umbrella espone `FileSystem`, `VirtualPath` e `AsyncFileReader`. |
| `src/IO/FileSystem/VirtualPathTests.cpp` | Scomposizione e composizione dei percorsi virtuali, senza disco. |
| `src/IO/FileSystem/FileSystemTests.cpp` | Lettura e scrittura su una cartella temporanea montata per ogni test. Gli errori tornano come valori (cartella del mount mancante, mount sconosciuto, file o cartella mancante). Una scrittura sostituisce il file senza lasciare residui. Un mount in sola lettura e un percorso che esce dal mount vengono rifiutati. |
| `src/IO/Async/AsyncFileReaderTests.cpp` | I byte arrivano al completamento sul thread che svuota la `MainThreadQueue`. Un file mancante dà `NotFound`. Il percorso viene copiato, quindi la stringa del chiamante può cambiare subito. La priorità viene rispettata, e un job cancellato non chiama il completamento. |

---

← [Tutti i test](../../README.md) · [Modulo `CE_IO`](../../../Source/Runtime/IO/README.md)
