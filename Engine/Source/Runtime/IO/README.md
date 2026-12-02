# CE_IO

The engine's file system: every file is read and written through a virtual path `<mount>://<relative>`, never by
building the path inside the bundle by hand.

Umbrella: `<CelestialEngine/IO/IO.hpp>`.

## Mounts

`main()` mounts the standard locations with `FileSystem::Initialize(argv[0], CE_APPLICATION_NAME)`:

| Mount | Access | Where (macOS) | For |
|-------|--------|---------------|-----|
| `engine://` | read-only | `Contents/Resources/Engine` | what the engine ships: the shaders |
| `resources://` | read-only | `Contents/Resources/Content` | what the application ships (`CONTENT` of `ce_configure_application`) |
| `config://` | read-write | `~/Library/Application Support/<app>` | user data: settings, `imgui.ini` |
| `cache://` | read-write | `~/Library/Caches/<app>` | rebuildable data only |

## Contents

| Header | What it offers |
|--------|----------------|
| `IO/FileSystem/FileSystem.hpp` | `Initialize`, `Mount` / `Unmount` / `IsMounted`, `Exists`, `ReadBytes` / `ReadText`, `WriteBytes` / `WriteText` (atomic writes), `ToNativePath`. |
| `IO/FileSystem/VirtualPath.hpp` | Parsing and composing virtual paths. |
| `IO/FileSystem/FileSystemError.hpp` | The errors, returned as `std::expected<T, FileSystemError>`. |
| `IO/Async/AsyncFileReader.hpp` | `AsyncFileReader(threads, MainThreadQueue&)`: `Read(virtualPath, priority, completion)` reads on a `JobSystem` of its own and delivers the result (`ReadResult`) on the main thread; it returns an `Async::JobHandle`. `Pause`, `Resume`, `GetPendingCount`. |

## Usage rules

- The file system neither throws nor logs a failed read: the caller decides.
- `ToNativePath` is only for APIs that open the file themselves (Metal's library loader, ImGui's ini).
- The asynchronous reader uses threads of its own, so a slow disk never holds the compute workers.

## Dependencies

PUBLIC `CE_Async`, `CE_Config`, `CE_Define`, `CE_Types`; PRIVATE `CE_Internal`, `CE_Tools` (only for `Initialize`'s
log). It knows no window, no backend and no ImGui, so a command-line tool can use it too.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/IO/README.md)

<br><br>
