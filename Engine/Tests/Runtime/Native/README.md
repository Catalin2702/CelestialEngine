# Test di `CE_Native`

Eseguibile `CE_TestsNative`, test CTest `NativeTests`, label `Engine;Native`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Native
./.exclude/build/clang/Out/Debug/Tests/CE_TestsNative --gtest_filter='<Suite>.*'
```

| File | Cosa copre |
|------|------------|
| `src/Apple/AppleHeadersTests.cpp` | L'umbrella espone i wrapper di metal-cpp. |
| `src/Apple/MetalCpp/AppKit/NsWindowEventDispatcherTests.cpp`, `NsViewEventDispatcherTests.cpp`, `src/Apple/MetalCpp/MetalKit/MtkViewDelegateTests.cpp` | I dispatcher inoltrano ogni callback nativo ai loro ascoltatori. I dispatcher non leggono mai i puntatori `NS::Event` / `MTK::View`, quindi bastano indirizzi finti: niente finestra, niente device. |

`Engine/Tests/CMakeLists.txt` aggiunge questa cartella solo su Apple: altrove non ci sarebbe niente da testare, quindi
non esistono né l'eseguibile né il test CTest `NativeTests`.

---

← [Tutti i test](../../README.md) · [Modulo `CE_Native`](../../../Source/Runtime/Native/README.md)
