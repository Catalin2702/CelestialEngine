# CelestialEngine Tests

Questa directory contiene i test dell'engine. Sta dentro `Engine/` perché i test appartengono all'engine: lo seguono
se viene incluso da un altro progetto, e si disattivano con `-DCE_BUILD_TESTS=OFF`.

## Struttura

L'albero dei test rispecchia quello di `Engine/Source/Runtime/`: ogni modulo del motore ha la sua directory con lo stesso
percorso interno dei sorgenti (`src/<Modulo>/<Area>/Platforms/<OS>/<API>/`).

```
Engine/Tests/
├── CMake/                 # Test del codice CMake del motore (script cmake -P)
├── Programs/
│   └── ShaderCompiler/    # Test di CE_ShaderCompiler
└── Runtime/
    └── <Modulo>/          # Un eseguibile CE_Tests<Modulo> per modulo
```

Cosa copre ogni cartella sta nel suo README:

| Test | Copre |
|------|-------|
| [`Runtime/Async`](Runtime/Async/README.md) | [`CE_Async`](../Source/Runtime/Async/README.md) |
| [`Runtime/Core`](Runtime/Core/README.md) | [`CE_Core`](../Source/Runtime/Core/README.md) |
| [`Runtime/Define`](Runtime/Define/README.md) | [`CE_Define`](../Source/Runtime/Define/README.md) |
| [`Runtime/Events`](Runtime/Events/README.md) | [`CE_Events`](../Source/Runtime/Events/README.md) |
| [`Runtime/IO`](Runtime/IO/README.md) | [`CE_IO`](../Source/Runtime/IO/README.md) |
| [`Runtime/Native`](Runtime/Native/README.md) | [`CE_Native`](../Source/Runtime/Native/README.md) |
| [`Runtime/RHI`](Runtime/RHI/README.md) | [`CE_RHI`](../Source/Runtime/RHI/README.md) |
| [`Runtime/Tools`](Runtime/Tools/README.md) | [`CE_Tools`](../Source/Runtime/Tools/README.md) |
| [`Runtime/Types`](Runtime/Types/README.md) | [`CE_Types`](../Source/Runtime/Types/README.md) |
| [`Runtime/Utility`](Runtime/Utility/README.md) | [`CE_Utility`](../Source/Runtime/Utility/README.md) |
| [`CMake`](CMake/README.md) | il CMake dell'engine |
| [`Programs/ShaderCompiler`](Programs/ShaderCompiler/README.md) | [`CE_ShaderCompiler`](../Source/Programs/ShaderCompiler/README.md) |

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
ctest -C Debug -L Async --output-on-failure    # Solo test Async
ctest -C Debug -L Core --output-on-failure     # Solo test Core
ctest -C Debug -L Define --output-on-failure   # Solo test Define
ctest -C Debug -L Events --output-on-failure   # Solo test Events
ctest -C Debug -L IO --output-on-failure       # Solo test IO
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
| `CE_TestsNative`   | `NativeTests` (solo Apple) | `Engine;Native` |
| `CE_TestsRHI`      | `RHITests`    | `Engine;RHI`       |
| `CE_TestsTools`    | `ToolsTests`  | `Engine;Tools`     |
| `CE_TestsTypes`    | `TypesTests`  | `Engine;Types`     |
| `CE_TestsUtility`  | `UtilityTests`| `Engine;Utility`   |
| `cmake -P`         | `CMakeRuntimeTests`, `CMakeApplicationTests` | `Engine;CMake` |
| `CE_ShaderCompiler`| `ShaderCompilerTests` (shader valido, rotto, stadio sconosciuto) | `Engine;ShaderCompiler` |

## Cosa viene testato (e cosa no)

I test sono **headless**: nessuno di essi apre una finestra, inizializza GLFW o crea un device Metal, così possono
girare anche senza display. Cosa copre ogni modulo è nel README della sua cartella (tabella sopra).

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

Vedi [CMake/README.md](CMake/README.md#aggiungere-un-test): basta un file `<Nome>Tests.cmake`, senza toccare nessun `CMakeLists.txt`.

---

← [README principale](../../README.md)
