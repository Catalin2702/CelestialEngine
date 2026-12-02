# Test di `CE_Events`

Eseguibile `CE_TestsEvents`, test CTest `EventsTests`, label `Engine;Events`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Events
./.exclude/build/clang/Out/Debug/Tests/CE_TestsEvents --gtest_filter='<Suite>.*'
```

Per ogni evento: costruttore e campi salvati, tipo, categorie, `ToString`, mutabilità.

| File | Cosa copre |
|------|------------|
| `src/Events/EventTests.cpp` | La base `I_Event`: tipo statico uguale a quello a run time, categorie combinate, `Consume` (un evento immutabile resta non gestito), `ToString` e formattazione. |
| `src/Events/EventMacrosTests.cpp` | `EVENT_CLASS_TYPE` ed `EVENT_CLASS_CATEGORY` generano i metodi richiesti. |
| `src/Events/KeyEventTests.cpp`, `MouseEventTests.cpp`, `WindowEventTests.cpp`, `ApplicationEventTests.cpp`, `RenderEventTests.cpp`, `GenericEventTests.cpp` | Gli eventi concreti, un file per header. |

---

← [Tutti i test](../../README.md) · [Modulo `CE_Events`](../../../Source/Runtime/Events/README.md)
