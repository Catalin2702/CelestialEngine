# Launch

What an application imports to run on the engine. It is not a library with sources of its own: its two files are used
by `CE_Engine` and by `ce_configure_application`.

| File | Role |
|------|------|
| `src/include/CelestialEngine/CelestialEngine.hpp` | The umbrella of the whole engine: it includes the umbrella of every module an application uses (Async, Core, Define, Events, IO, RHI, Tools, Types, Utility) and nothing else. Its folder is `CE_Engine`'s include directory. |
| `src/source/CelestialEngine/EntryPoint.cpp` | `main()`: initialises the log, reads the command line (`Core::InitFromCommandLine`), mounts the file system (`IO::FileSystem::Initialize`), builds the `Application` around `CE::CreateApplicationClient()` and runs it. |

## Usage rules

- **An application does not define `main()`.** `ce_configure_application` adds `EntryPoint.cpp` to the executable's
  sources. It must be there because macOS never takes the entry point from a dylib, and because it needs that
  application's `CE_APPLICATION_NAME`. An executable that brings its own `main()` uses
  `ce_configure_application(... NO_ENTRY_POINT)`.
- The application defines only `CE::CreateApplicationClient()`. Write it qualified (`... CE::CreateApplicationClient() {`)
  or inside `namespace CE { }`. Under `using namespace CE` at global scope it becomes a different function and the link
  fails.
- `<CelestialEngine/CelestialEngine.hpp>` includes everything. To compile less, include the umbrella of the module you
  need (`<CelestialEngine/Core/Core.hpp>`) or the single header.

---

← [Main README](../../../README.md)

<br><br>
