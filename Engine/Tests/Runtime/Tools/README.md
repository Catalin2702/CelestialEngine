# Test di `CE_Tools`

Eseguibile `CE_TestsTools`, test CTest `ToolsTests`, label `Engine;Tools`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Tools
./.exclude/build/clang/Out/Debug/Tests/CE_TestsTools --gtest_filter='<Suite>.*'
```

| File | Cosa copre |
|------|------------|
| `src/Tools/Log/LogTests.cpp` | `Log::Init` e `Shutdown` ripetuti o fuori ordine non danno errori. Un nome inutilizzabile non rompe niente. Una seconda `Init` con un altro nome tiene i logger della prima. Core e client sono due logger distinti e validi dopo `Init`. |

I test chiamano `Log::Init()` senza nome, quindi scrivono solo su stderr e mai nel file di log di un'applicazione,
nemmeno in Dist.

---

← [Tutti i test](../../README.md) · [Modulo `CE_Tools`](../../../Source/Runtime/Tools/README.md)
