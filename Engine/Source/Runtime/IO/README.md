# CE_IO

Il file system dell'engine: ogni file si legge e si scrive attraverso un percorso virtuale `<mount>://<relativo>`, mai
costruendo a mano il percorso dentro il bundle.

Umbrella: `<CelestialEngine/IO/IO.hpp>`.

## Mount

`main()` monta le posizioni standard con `FileSystem::Initialize(argv[0], CE_APPLICATION_NAME)`:

| Mount | Accesso | Dove (macOS) | Per cosa |
|-------|---------|--------------|----------|
| `engine://` | sola lettura | `Contents/Resources/Engine` | quello che distribuisce l'engine: gli shader |
| `resources://` | sola lettura | `Contents/Resources/Content` | quello che distribuisce l'applicazione (`CONTENT` di `ce_configure_application`) |
| `config://` | lettura e scrittura | `~/Library/Application Support/<app>` | dati dell'utente: impostazioni, `imgui.ini` |
| `cache://` | lettura e scrittura | `~/Library/Caches/<app>` | solo dati ricostruibili |

## Contenuto

| Header | Cosa offre |
|--------|------------|
| `IO/FileSystem/FileSystem.hpp` | `Initialize`, `Mount` / `Unmount` / `IsMounted`, `Exists`, `ReadBytes` / `ReadText`, `WriteBytes` / `WriteText` (scritture atomiche), `ToNativePath`. |
| `IO/FileSystem/VirtualPath.hpp` | Scomposizione e composizione dei percorsi virtuali. |
| `IO/FileSystem/FileSystemError.hpp` | Gli errori, restituiti come `std::expected<T, FileSystemError>`. |
| `IO/Async/AsyncFileReader.hpp` | `AsyncFileReader(threads, MainThreadQueue&)`: `Read(virtualPath, priority, completion)` legge su un `JobSystem` suo e consegna il risultato (`ReadResult`) sul thread principale; restituisce un `Async::JobHandle`. `Pause`, `Resume`, `GetPendingCount`. |

## Regole d'uso

- Il file system non lancia eccezioni e non scrive nel log quando una lettura fallisce: decide il chiamante.
- `ToNativePath` serve solo alle API che aprono il file da sole (il loader delle librerie Metal, l'ini di ImGui).
- Il lettore asincrono usa thread propri, così un disco lento non occupa i worker di calcolo.

## Dipendenze

PUBLIC `CE_Async`, `CE_Config`, `CE_Define`, `CE_Types`; PRIVATE `CE_Internal`, `CE_Tools` (solo per il log di
`Initialize`). Non conosce né finestre né backend né ImGui, quindi lo può usare anche uno strumento da riga di comando.

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/IO/README.md)
