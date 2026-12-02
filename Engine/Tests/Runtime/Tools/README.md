# `CE_Tools` tests

Executable `CE_TestsTools`, CTest test `ToolsTests`, label `Engine;Tools`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Tools
./.exclude/build/clang/Out/Debug/Tests/CE_TestsTools --gtest_filter='<Suite>.*'
```

| File | What it covers |
|------|----------------|
| `src/Tools/Log/LogTests.cpp` | Repeated or out-of-order `Log::Init` and `Shutdown` raise no error. An unusable name breaks nothing. A second `Init` with another name keeps the first one's loggers. Core and client are two distinct loggers, both valid after `Init`. |

The tests call `Log::Init()` with no name, so they write to stderr only and never to an application's log file, not
even in Dist.

---

← [All tests](../../README.md) · [`CE_Tools` module](../../../Source/Runtime/Tools/README.md)

<br><br>
