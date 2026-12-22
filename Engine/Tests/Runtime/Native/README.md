# `CE_Native` tests

Executable `CE_TestsNative`, CTest test `NativeTests`, label `Engine;Native`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Native
./.exclude/build/clang/Out/Debug/Tests/CE_TestsNative --gtest_filter='<Suite>.*'
```

| File | What it covers |
|------|----------------|
| `src/Apple/AppleHeadersTests.cpp` | The umbrella exposes the metal-cpp wrappers. |
| `src/Apple/QuartzCore/ViewDisplayLinkTests.cpp` | `TimeIntoFrame` (0 is the vsync, 1 the next one, a quarter is 2.08 ms at 120 Hz and 4.17 ms at 60 Hz, `constexpr`), `Now` moving forward. On a view in no window - on no screen, so its link never fires, like a minimised window: creating and destroying the link returns, `WaitForNextFrame` times out, pause and resume are safe, two links on one view coexist. That the link really ticks at the display's rate needs a window on a screen: it is measured with Instruments, not tested. |
| `src/Apple/MetalCpp/AppKit/NsWindowEventDispatcherTests.cpp`, `NsViewEventDispatcherTests.cpp`, `src/Apple/MetalCpp/MetalKit/MtkViewDelegateTests.cpp` | The dispatchers forward every native callback to their listeners. They never read the `NS::Event` / `MTK::View` pointers, so fake addresses are enough: no window, no device. |

`Engine/Tests/CMakeLists.txt` adds this folder on Apple only: elsewhere there would be nothing to test, so neither the
executable nor the `NativeTests` CTest test exists.

---

← [All tests](../../README.md) · [`CE_Native` module](../../../Source/Runtime/Native/README.md)

<br><br>
