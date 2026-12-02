# `CE_Define` tests

Executable `CE_TestsDefine`, CTest test `DefineTests`, label `Engine;Define`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Define
./.exclude/build/clang/Out/Debug/Tests/CE_TestsDefine --gtest_filter='<Suite>.*'
```

| File | What it covers |
|------|----------------|
| `src/CompilationTests.cpp` | The `BIND_FN_*` macros: they make a lambda usable as a `std::function`, forward the arguments (perfect forwarding), and the `_ON` variants bind an instance other than `this`. |

---

← [All tests](../../README.md) · [`CE_Define` module](../../../Source/Runtime/Define/README.md)

<br><br>
