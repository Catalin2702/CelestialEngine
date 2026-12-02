# `CE_Utility` tests

Executable `CE_TestsUtility`, CTest test `UtilityTests`, label `Engine;Utility`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Utility
./.exclude/build/clang/Out/Debug/Tests/CE_TestsUtility --gtest_filter='<Suite>.*'
```

| File | What it covers |
|------|----------------|
| `src/UtilityHeadersTests.cpp` | The umbrella exposes the module and pulls in no application code (neither ImGui nor Core). |
| `src/Delegate/DelegateTests.cpp` | `Delegate` from a free function, a method and a const method; forwarding of arguments and return value; equality. |
| `src/Delegate/DispatcherTests.cpp` | `UnicastDispatcher` (the first `Bind` stays, `Unbind`, dispatch with no listener), `CallbackDispatcher` (return value), `MulticastDispatcher` and `Subscription`. |
| `src/Manipulation/StringManipulationTests.cpp` | The string functions (`ToLowerCase`, ...). |
| `src/Time/ChronometerTests.cpp` | `Chronometer`: starts at construction, `Stop` freezes the measure and is idempotent, sub-millisecond precision. |

---

← [All tests](../../README.md) · [`CE_Utility` module](../../../Source/Runtime/Utility/README.md)

<br><br>
