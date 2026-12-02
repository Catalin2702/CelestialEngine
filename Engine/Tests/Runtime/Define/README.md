# Test di `CE_Define`

Eseguibile `CE_TestsDefine`, test CTest `DefineTests`, label `Engine;Define`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Define
./.exclude/build/clang/Out/Debug/Tests/CE_TestsDefine --gtest_filter='<Suite>.*'
```

| File | Cosa copre |
|------|------------|
| `src/CompilationTests.cpp` | Le macro `BIND_FN_*`: creano una lambda utilizzabile come `std::function`, inoltrano gli argomenti (perfect forwarding), e le varianti `_ON` legano un'istanza diversa da `this`. |

---

← [Tutti i test](../../README.md) · [Modulo `CE_Define`](../../../Source/Runtime/Define/README.md)
