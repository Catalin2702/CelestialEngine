# CE_Native

Lo strato sottile verso il sistema operativo, per quello che le librerie multipiattaforma non coprono. `CE_Native` è
un target `INTERFACE` che porta la parte della piattaforma su cui si compila.

## Piattaforme

- **Apple** (`Native/Platforms/Apple/`, libreria `CE_Apple`, umbrella `Native/Platforms/Apple/Apple.hpp`): wrapper
  AppKit, MetalKit e QuartzCore scritti con metal-cpp:
  - `NsApplicationDelegate`, `NsWindowEventDispatcher`, `NsViewEventDispatcher`, `NsWindowColorSpace` (AppKit);
  - `MtkViewDelegate` (MetalKit), `CaMetalDisplayLinkDelegate` (QuartzCore), `NsAutoreleasePool` (Foundation).

  `CE_Apple` compila anche l'implementazione di metal-cpp (`NS_PRIVATE_IMPLEMENTATION`): è l'unica libreria che lo fa,
  e tutte le chiamate Metal dell'engine linkano quella.
- **Windows** (`Native/Platforms/Windows/DllSearchBootstrap.cpp`): insegna all'eseguibile dove cercare le DLL dei
  moduli. Non sta in una libreria: `ce_enable_dll_bootstrap` lo compila dentro ogni eseguibile.

## Regole d'uso

I dispatcher inoltrano i callback nativi a un `Utility::Dispatcher`: non leggono gli oggetti nativi che ricevono.

## Dipendenze

`CE_Apple`: PUBLIC `CE_Config`, `CE_Define`, `CE_Utility`, metal-cpp; PRIVATE `CE_Internal`. Niente ImGui, niente
`CE_Tools`.

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/Native/README.md)
