# Launch

L'ingresso dell'engine, per le applicazioni. Non è una libreria con dei sorgenti suoi: i suoi due file vengono usati da
`CE_Engine` e da `ce_configure_application`.

| File | Ruolo |
|------|-------|
| `src/include/CelestialEngine/CelestialEngine.hpp` | L'umbrella di tutto l'engine (Async, Core, Define, Events, IO, RHI, ...) e gli alias di comodo (`Application`, `Log`, `FileSystem`, `Input`, ...). La sua cartella è la directory di include di `CE_Engine`. |
| `src/source/CelestialEngine/EntryPoint.cpp` | `main()`: inizializza il log, legge la riga di comando (`Core::InitFromCommandLine`), monta il file system (`IO::FileSystem::Initialize`), costruisce l'`Application` attorno a `CE::CreateApplicationClient()` e la esegue. |

## Regole d'uso

- **Un'applicazione non definisce `main()`.** `ce_configure_application` aggiunge `EntryPoint.cpp` ai sorgenti
  dell'eseguibile. Deve stare lì perché macOS non prende il punto d'ingresso da una dylib, e perché ha bisogno del
  `CE_APPLICATION_NAME` di quell'applicazione. Chi porta un suo `main()` usa `ce_configure_application(... NO_ENTRY_POINT)`.
- L'applicazione definisce solo `CE::CreateApplicationClient()`. Va scritta qualificata (`... CE::CreateApplicationClient() {`)
  o dentro `namespace CE { }`. Con `using namespace CE` a livello globale diventa un'altra funzione e il link fallisce.
- `<CelestialEngine/CelestialEngine.hpp>` include tutto. Per compilare meno, includere l'umbrella del modulo che serve
  (`<CelestialEngine/Core/Core.hpp>`) o l'header singolo.

---

← [README principale](../../../README.md)
