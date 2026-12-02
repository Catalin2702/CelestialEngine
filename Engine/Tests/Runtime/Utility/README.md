# Test di `CE_Utility`

Eseguibile `CE_TestsUtility`, test CTest `UtilityTests`, label `Engine;Utility`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Utility
./.exclude/build/clang/Out/Debug/Tests/CE_TestsUtility --gtest_filter='<Suite>.*'
```

| File | Cosa copre |
|------|------------|
| `src/UtilityHeadersTests.cpp` | L'umbrella espone il modulo e non tira dentro codice dell'applicazione (né ImGui né Core). |
| `src/Delegate/DelegateTests.cpp` | `Delegate` da funzione libera, metodo e metodo const; inoltro di argomenti e valore di ritorno; uguaglianza. |
| `src/Delegate/DispatcherTests.cpp` | `UnicastDispatcher` (il primo `Bind` resta, `Unbind`, dispatch senza ascoltatori), `CallbackDispatcher` (valore di ritorno), `MulticastDispatcher` e `Subscription`. |
| `src/Manipulation/StringManipulationTests.cpp` | Le funzioni sulle stringhe (`ToLowerCase`, ...). |
| `src/Time/ChronometerTests.cpp` | `Chronometer`: parte alla costruzione, `Stop` congela la misura ed è idempotente, precisione sotto il millisecondo. |

---

← [Tutti i test](../../README.md) · [Modulo `CE_Utility`](../../../Source/Runtime/Utility/README.md)
