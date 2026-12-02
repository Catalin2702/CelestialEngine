# `CE_Native` tests

Executable `CE_TestsNative`, CTest test `NativeTests`, label `Engine;Native`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Native
./.exclude/build/clang/Out/Debug/Tests/CE_TestsNative --gtest_filter='<Suite>.*'
```

| File | What it covers |
|------|----------------|
| `src/Apple/AppleHeadersTests.cpp` | The umbrella exposes the metal-cpp wrappers. |
| `src/Apple/MetalCpp/AppKit/NsWindowEventDispatcherTests.cpp`, `NsViewEventDispatcherTests.cpp`, `src/Apple/MetalCpp/MetalKit/MtkViewDelegateTests.cpp` | The dispatchers forward every native callback to their listeners. They never read the `NS::Event` / `MTK::View` pointers, so fake addresses are enough: no window, no device. |

`Engine/Tests/CMakeLists.txt` adds this folder on Apple only: elsewhere there would be nothing to test, so neither the
executable nor the `NativeTests` CTest test exists.

---

← [All tests](../../README.md) · [`CE_Native` module](../../../Source/Runtime/Native/README.md)

<br><br>
