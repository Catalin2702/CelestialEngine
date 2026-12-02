# Test di `CE_Core`

Eseguibile `CE_TestsCore`, test CTest `CoreTests`, label `Engine;Core`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Core
./.exclude/build/clang/Out/Debug/Tests/CE_TestsCore --gtest_filter='<Suite>.*'
```

Nessun test apre una finestra, inizializza GLFW o crea un device Metal. Quello che dipende da una finestra si prova
attraverso gli hub e i loro eventi; il renderer su un device finto.

| File | Cosa copre |
|------|------------|
| `src/Core/CoreHeadersTests.cpp` | Gli umbrella espongono ogni sotto-modulo; le finestre sono superfici dell'RHI (`RHI::I_Surface`). |
| `src/Core/VersionTests.cpp` | La versione dell'engine è `MAJOR.MINOR.PATCH`. |
| `src/Core/CMD/` | Il parsing delle opzioni della finestra (forme lunghe e corte, un'opzione sconosciuta saltata insieme al suo valore, `--title` ignorato). `InitFromCommandLine` rifiuta un'API grafica non compilata o un valore non valido senza salvare niente in `Config`. |
| `src/Core/Config/ConfigTests.cpp` | `Config`: `GetWindowProps` restituisce una copia, `UpdateWindowProps` modifica sul posto; con più thread nessun incremento va perso e una lettura non vede mai proprietà a metà. |
| `src/Core/Hub/Events/` | La traduzione degli eventi in `CE_Events` (`GlfwEventHubDispatcher`, `CocoaEventHubDispatcher`) e le tabelle dei codici tasto GLFW e Cocoa. |
| `src/Core/Input/` | Lo stato dell'input guidato dagli eventi dell'hub, non dal polling del sistema; `KeyShortcut`. |
| `src/Core/Layers/` | Ciclo di vita di un layer e `LayerStack` (layer prima degli overlay, proprietà condivisa, rimozione); la conversione dei tasti verso ImGui; il bridge verso il backend Metal di ImGui, solo che le funzioni esistano e linkino. |
| `src/Core/Render/Camera/` | `FreeCameraController` (cattura del cursore, movimento, rilascio in `OnDetach`) e `MouseLook` (pitch limitato, orizzonte in piano). |
| `src/Core/Render/Renderer/ForwardRendererTests.cpp` | Il `ForwardRenderer` su un device e una swapchain finti: il target della scena è il gemello sRGB del formato della swapchain; la texture e il sampler di un comando vanno a `BASE_COLOR_TEXTURE_SLOT`, e un comando senza texture non lega niente. |
| `src/Core/Render/Renderer/RenderStatsTests.cpp` | I contatori di `RenderStats`. |
| `src/Core/Render/Texture/ImageTests.cpp` | `Image::Load` attraverso il file system: un PNG su un mount temporaneo diventa RGBA8, con la riga in alto per prima; lo spazio colore sceglie il formato (`RGBA8UnormSrgb` o `RGBA8Unorm`) e non tocca i byte; un file che non è un'immagine, un file mancante o un mount sconosciuto danno `nullopt`. `Image::Decode` su byte in memoria dà la stessa immagine di `Load`; byte vuoti o che non sono un'immagine danno `nullopt`. |

`src/TestEventHub.hpp` è un hub finto, condiviso dai test che hanno bisogno di eventi.

**Non coperti:** `Application`, `GlfwWindow`, `CocoaWindow`, le piattaforme (`GlfwPlatform`, `CocoaPlatform`) e i layer
ImGui concreti. Hanno bisogno di una finestra o di una GPU vera.

---

← [Tutti i test](../../README.md) · [Modulo `CE_Core`](../../../Source/Runtime/Core/README.md)
