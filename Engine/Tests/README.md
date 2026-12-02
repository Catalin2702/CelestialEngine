# CelestialEngine Tests

Questa directory contiene i test dell'engine. Sta dentro `Engine/` perché i test appartengono all'engine: lo seguono
se viene incluso da un altro progetto, e si disattivano con `-DCE_BUILD_TESTS=OFF`.

## Struttura

L'albero dei test rispecchia quello di `Engine/Source/Runtime/`: ogni modulo del motore ha la sua directory con lo stesso
percorso interno dei sorgenti (`src/<Modulo>/<Area>/Platforms/<OS>/<API>/`).

```
Engine/Tests/
├── CMake/          # Test del codice CMake del motore (script cmake -P), due suite:
│   ├── Runtime/        #   quello che configura il motore (Engine/CMake: CERenderBackends, ...)
│   ├── Applications/   #   quello con cui si costruiscono app e programmi (CEApplication.cmake)
│   └── Support/        #   il runner delle suite e i controlli condivisi (Expect.cmake), non sono test
├── Programs/
│   └── ShaderCompiler/  # Test di CE_ShaderCompiler, eseguito come lo esegue la build (data/: shader di prova)
└── Runtime/
    ├── Async/      # Test per CE_Async (JobHandle, JobPriority, MainThreadQueue, JobSystem: priorità, pausa, cancellazione, distruzione)
    ├── Core/       # Test per CE_Core (CMD, Config, Input, Layers e helper ImGui, bridge ImGui-Metal, Hub e codici tasto GLFW/Cocoa,
    │               #   camera, ForwardRenderer con un RHI finto, decodifica delle immagini)
    ├── Define/     # Test per CE_Define (BIND_FN_*)
    ├── Events/     # Test per CE_Events (eventi e macro EVENT_CLASS_*)
    ├── IO/         # Test per CE_IO (VirtualPath: Parse, Compose, Mount; FileSystem su cartelle temporanee; AsyncFileReader)
    ├── Native/     # Test per CE_Native (dispatcher AppKit/MetalKit)
    ├── RHI/        # Test per CE_RHI (header, BufferLayout, descrittori, Viewport, conversioni OpenGL dei sampler e degli altri tipi, riflessione degli shader)
    ├── Tools/      # Test per CE_Tools (logging)
    ├── Types/      # Test per CE_Types (BIT, key code, render, window, build) - niente conversioni verso i backend
    └── Utility/    # Test per CE_Utility (Delegate, Dispatcher, String, Time; che l'umbrella non porti dentro ImGui o Core)
```

## Eseguire i Test

I comandi vanno lanciati dalla directory di build (per esempio `.exclude/build/clang`).

### Tutti i test del progetto

```bash
cd .exclude/build/clang
ctest -C Debug --output-on-failure
# oppure
cmake --build . --target RunAllTests
```

### Solo i test di Engine

```bash
ctest -C Debug -L Engine --output-on-failure
# oppure
cmake --build . --target RunEngineTests
```

### Test specifici per modulo

```bash
ctest -C Debug -L Core --output-on-failure     # Solo test Core
ctest -C Debug -L Define --output-on-failure   # Solo test Define
ctest -C Debug -L Events --output-on-failure   # Solo test Events
ctest -C Debug -L Native --output-on-failure   # Solo test Native
ctest -C Debug -L RHI --output-on-failure      # Solo test RHI
ctest -C Debug -L Tools --output-on-failure    # Solo test Tools
ctest -C Debug -L Types --output-on-failure    # Solo test Types
ctest -C Debug -L Utility --output-on-failure  # Solo test Utility
ctest -C Debug -L CMake --output-on-failure    # Solo test delle funzioni CMake
ctest -C Debug -L ShaderCompiler --output-on-failure  # Solo test di CE_ShaderCompiler
```

### Test con output verbose

```bash
ctest --verbose
```

### Solo test falliti

```bash
ctest --rerun-failed --output-on-failure
```

### Un singolo caso di test

Gli eseguibili stanno nella cartella di build, in `Out/<config>/Tests/`, e accettano i filtri di GoogleTest:

```bash
./.exclude/build/clang/Out/Debug/Tests/CE_TestsCore --gtest_filter='InputTest.*'
```

## Eseguibili e Label

| Eseguibile         | Test CTest    | Label              |
|--------------------|---------------|--------------------|
| `CE_TestsAsync`    | `AsyncTests`  | `Engine;Async`     |
| `CE_TestsCore`     | `CoreTests`   | `Engine;Core`      |
| `CE_TestsDefine`   | `DefineTests` | `Engine;Define`    |
| `CE_TestsEvents`   | `EventsTests` | `Engine;Events`    |
| `CE_TestsIO`       | `IOTests`     | `Engine;IO`        |
| `CE_TestsNative`   | `NativeTests` | `Engine;Native`    |
| `CE_TestsRHI`      | `RHITests`    | `Engine;RHI`       |
| `CE_TestsTools`    | `ToolsTests`  | `Engine;Tools`     |
| `CE_TestsTypes`    | `TypesTests`  | `Engine;Types`     |
| `CE_TestsUtility`  | `UtilityTests`| `Engine;Utility`   |
| `cmake -P`         | `CMakeRuntimeTests`, `CMakeApplicationTests` | `Engine;CMake` |
| `CE_ShaderCompiler`| `ShaderCompilerTests` (shader valido, rotto, stadio sconosciuto) | `Engine;ShaderCompiler` |

## Cosa viene testato (e cosa no)

I test sono **headless**: nessuno di essi apre una finestra, inizializza GLFW o crea un device Metal, così possono
girare anche senza display. Questo determina cosa è coperto:

- **Core**: il parsing della riga di comando (compreso il valore di un'opzione sconosciuta, saltato con lei) e `Config`, lo stato dell'input (guidato dagli eventi dell'hub, non
  dal polling del sistema operativo), lo stack dei layer, la conversione dei tasti verso ImGui e il bridge verso il
  backend Metal di ImGui (solo che le funzioni esistano e linkino), la traduzione degli eventi degli hub (`GlfwEventHubDispatcher`, `CocoaEventHubDispatcher`), il
  `ForwardRenderer` su device e swapchain finti (target della scena gemello sRGB del formato della swapchain, texture e sampler di un comando legati a `BASE_COLOR_TEXTURE_SLOT`,
  niente per un comando senza texture), `Image::Load` attraverso il file system (un PNG su un mount temporaneo diventa
  RGBA8, riga in alto per prima; lo spazio colore sceglie il formato, `RGBA8UnormSrgb` o `RGBA8Unorm`, e non tocca i byte; file non immagine, mancante o mount sconosciuto danno `nullopt`), `Image::Decode` su byte già in memoria (stessa immagine di `Load`; byte che non sono un'immagine o vuoti danno `nullopt`), e che le finestre
  siano superfici dell'RHI (`RHI::I_Surface`).
- **RHI**: le parti che non toccano la GPU - `BufferLayout`, descrittori di pass e pipeline, `Viewport`, la catena di
  mip di `TextureDescriptor` (`GetFullMipLevelCount` sul lato più lungo, `IsValidMipLevelCount`: da 1 alla catena
  completa, più di un livello solo con `initialData`), conversioni verso OpenGL (filtro di minificazione che fonde il
  `MipFilter`, filtro di ingrandimento, modalità di indirizzamento, un `SamplerDescriptor` vuoto trilineare e
  clampato) e i default di `SamplerDescriptor` - e che ogni umbrella dell'RHI compili da solo, senza header di Core. `CE_TestsRHI` linka `CE_RHI` e
  non `CE_Core`: se l'RHI tornasse a dipendere da Core, il test non linkerebbe più. Legge anche i file generati dalla
  build degli shader (`CE_SHADERS_GENERATED_DIR`): la riflessione deve avere i blocchi di costanti agli slot e con le
  dimensioni di `ShaderConstants.hpp`, gli ingressi del vertex shader nell'ordine di `BufferLayout`, le uscite del
  vertex uguali agli ingressi del fragment; il GLSL deve essere 4.10 senza `binding`, l'MSL deve avere gli entry point
  e gli indici `buffer(1)`, `buffer(2)`, `texture(0)`; per `TexturedFragment` `baseColorTexture` è l'unica
  immagine campionata, a `BASE_COLOR_TEXTURE_SLOT`, con `texture(0)` e `sampler(0)` nell'MSL.
- **CMake**: due test, uno per suite, ognuno esegue tutti i file `*.cmake` della sua cartella in un processo `cmake -P`
  a testa e riporta l'esito di ogni file (`ctest -L CMake -V` mostra le righe `[ OK ]` / `[ FAILED ]`).
  - `CMakeRuntimeTests` (`Runtime/`): `RenderBackendsTests` - `CE_RENDER_BACKENDS` risolto in backend, default,
    finestre derivate e feature vcpkg (maiuscole/minuscole, virgole, duplicati, `All`/`Native` espansi sul posto; nomi
    sconosciuti, selezione vuota e backend non implementati rifiutati con il loro motivo).
  - `CMakeApplicationTests` (`Applications/`): `ApplicationContentTests` - `ce_collect_application_content` su una
    cartella finta (file annidati, ordine, `.DS_Store` e `.git/` esclusi), senza configurare un'applicazione.
- **ShaderCompiler**: il programma su uno shader valido (tutte le uscite), uno con un errore (il messaggio indica
  `file:riga`) e un'estensione sconosciuta.
- **Native**: i dispatcher AppKit/MetalKit, verificati sull'inoltro dei callback nativi (i
  puntatori `NS::Event` / `MTK::View` non vengono mai dereferenziati dai dispatcher, quindi bastano indirizzi finti).
- **Types**: oltre a interi, key code e enum, la curva sRGB di `CelestialEngine/Types/Render/Color.hpp` (estremi fissi, 0.5 ↔ 0.214 / 0.735, tratto lineare vicino al nero, continuità ai raccordi, ogni byte 0-255 sopravvive a decodifica + codifica, alpha intatto, nomi di `ColorSpace`) e i gemelli sRGB di `PixelFormat` (`IsSrgb`, `WithSrgb` che tiene l'ordine dei canali e lascia stare float/depth/`None`, `WithoutSrgb` suo inverso, stessa dimensione).
- **Events / Types / Define / Tools / Utility**: interamente coperti, non dipendono dalla piattaforma.
- **IO**: `VirtualPath` senza disco, `FileSystem` su una cartella temporanea montata per ogni test. `Initialize` non
  viene chiamato: monterebbe le cartelle vere dell'utente (`~/Library/Application Support`, `~/Library/Caches`).
  `AsyncFileReader`: i byte arrivano al completamento sul thread che svuota la `MainThreadQueue`, un file mancante dà
  `NotFound`, il percorso viene copiato (la stringa del chiamante può cambiare subito), la priorità viene rispettata e
  un job cancellato non chiama il completamento.
- **Async**: tutto senza GPU né finestre. `JobHandle` vuoto e move-only, nomi e ordine di `JobPriority`; la
  `MainThreadQueue` esegue una volta, in ordine, sul thread di `Drain`, salta i token fermati (anche fermati da un task
  dello stesso `Drain`), rimanda al `Drain` successivo quello che un task posta, e non chiama niente nel distruttore; il
  `JobSystem` consegna risultati e `void`, serve per priorità e poi per ordine d'arrivo, rispetta `Pause`/`Resume`,
  cancella prima, durante e dopo il lavoro (anche distruggendo, spostando o riassegnando l'handle), e nel distruttore
  scarta i job in attesa e aspetta quello in corso. Un test di carico (4 worker, 64 job) controlla che ogni job giri
  una volta sola.

Non sono coperti da test automatici i componenti che richiedono una finestra o una GPU reale: `GlfwWindow`,
`CocoaWindow`, `Application`, le piattaforme (`GlfwPlatform`, `CocoaPlatform`), i device e le swapchain
(`OpenGlGraphicDevice`, `MetalGraphicDevice`, `OpenGlSwapchain`, `MetalSwapchain`), l'esecuzione degli shader sulla
GPU e i layer ImGui concreti. Le parti *logiche* di quei percorsi (conversione dei codici tasto, creazione e instradamento
degli eventi, gestione dello stato) sono però testate attraverso gli hub e i moduli Types/Native.

## Aggiungere Nuovi Test

1. Crea il file di test in `Engine/Tests/Runtime/<Modulo>/src/...`, rispecchiando il percorso del sorgente testato.
2. Aggiungilo alla lista `SOURCES` del `CMakeLists.txt` del modulo (i file specifici per macOS vanno nel blocco
   `$<$<PLATFORM_ID:Darwin>:...>`).
3. Se si tratta di un modulo nuovo, crea il suo `CMakeLists.txt`:

```cmake
set(SOURCES
	src/MyModuleTests.cpp
)

add_executable(CE_TestsMyModule ${SOURCES})

target_link_libraries(CE_TestsMyModule PRIVATE
	CE_Config
	CE_TestConfig
	CE_MyModule
	GTest::gtest_main
)

add_test(NAME MyModuleTests
	COMMAND CE_TestsMyModule
	WORKING_DIRECTORY $<TARGET_FILE_DIR:CE_TestsMyModule>
)

set_tests_properties(MyModuleTests PROPERTIES
	LABELS "Engine;MyModule"
)

# Out/<config>/Tests/, and the module libraries found on every platform
ce_set_output_subdirectory(CE_TestsMyModule Tests)
ce_enable_dll_bootstrap(CE_TestsMyModule)
ce_set_dll_search_rpath(CE_TestsMyModule "../DLL")
ce_embed_apple_modules_beside(CE_TestsMyModule Tests)
```

4. Aggiungi la subdirectory in `Engine/Tests/CMakeLists.txt`: `add_subdirectory(Runtime/MyModule)`.

### Aggiungere un test CMake

Un file `<Nome>Tests.cmake` in `Engine/Tests/CMake/Runtime/` (codice che configura il motore) o
`Engine/Tests/CMake/Applications/` (codice per app e programmi): la suite lo trova da sola, senza toccare nessun
`CMakeLists.txt`. Riceve `CE_ENGINE_CMAKE_DIR`, `SUPPORT_DIR` e una `WORK_DIR` vuota tutta sua; include
`${SUPPORT_DIR}/Expect.cmake` per `expect_equal`, `expect_match` e `run_cmake_script` (per il codice che si ferma
con `FATAL_ERROR`, da eseguire in un processo a parte). Un `FATAL_ERROR` fa fallire il file.
