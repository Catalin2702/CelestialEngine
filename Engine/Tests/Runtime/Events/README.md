# `CE_Events` tests

Executable `CE_TestsEvents`, CTest test `EventsTests`, label `Engine;Events`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Events
./.exclude/build/clang/Out/Debug/Tests/CE_TestsEvents --gtest_filter='<Suite>.*'
```

For every event: constructor and stored fields, type, categories, `ToString`, mutability.

| File | What it covers |
|------|----------------|
| `src/Events/EventTests.cpp` | The `I_Event` base: static type equal to the run-time one, combined categories, `Consume` (an immutable event stays unhandled), `ToString` and formatting. |
| `src/Events/EventMacrosTests.cpp` | `EVENT_CLASS_TYPE` and `EVENT_CLASS_CATEGORY` generate the required methods. |
| `src/Events/KeyEventTests.cpp`, `MouseEventTests.cpp`, `WindowEventTests.cpp`, `ApplicationEventTests.cpp`, `RenderEventTests.cpp`, `GenericEventTests.cpp` | The concrete events, one file per header. |

---

← [All tests](../../README.md) · [`CE_Events` module](../../../Source/Runtime/Events/README.md)

<br><br>
