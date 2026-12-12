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
| `IO/FileSystem/FileSystem.hpp` | `Initialize`, `Mount` / `Unmount` / `IsMounted`, `Exists`, `ReadBytes` / `ReadText`, `ReadByteRange` (at most `maxCount` bytes from an offset, cut to the file's end: a file's head without the rest), `WriteBytes` / `WriteText` (atomic writes), `ToNativePath`. |
| `IO/FileSystem/VirtualPath.hpp` | Parsing and composing virtual paths. |
| `IO/FileSystem/FileSystemError.hpp` | The errors, returned as `std::expected<T, FileSystemError>`. |
| `IO/Async/AsyncFileReader.hpp` | `AsyncFileReader(threads, MainThreadQueue&)`: `ReadBytes(virtualPath, priority, completion)` and `ReadText(...)` read on a `JobSystem` of its own and deliver the result (`ReadBytesResult`, `ReadTextResult`) on the main thread; they return an `Async::JobHandle`. `AsyncReadBytes(virtualPath, priority)` / `AsyncReadText(...)` are the same reads for a coroutine: `co_await` them for the result (an `Async::Awaiter`; the path is copied, the read starts when awaited). `DeferReadBytes(virtualPath, priority)` / `DeferReadText(...)` / `DeferReadByteRange(virtualPath, offset, maxCount, priority)` are the read as the first step of an `Async::Chain`: add `Then` steps on another job system (`co_await reader.DeferReadBytes(path, priority).Then(jobs, decode)`) and only the last result comes back to the main thread. `Pause`, `Resume`, `GetPendingCount`. |

## Usage rules

- The file system neither throws nor logs a failed read: the caller decides.
- `ToNativePath` is only for APIs that open the file themselves (Metal's library loader, ImGui's ini).
- The asynchronous reader uses threads of its own, so a slow disk never holds the compute workers.
- The completion forms stay public: they start reads in parallel (one `JobHandle` each) and serve code that is not a
  coroutine; the awaitable forms read best inside a chain of steps; the `Defer` forms when the read is followed by
  work that needs no main thread (a decode).

## Dependencies

PUBLIC `CE_Async`, `CE_Config`, `CE_Define`, `CE_Types`; PRIVATE `CE_Internal`, `CE_Tools` (only for `Initialize`'s
log). It knows no window, no backend and no ImGui, so a command-line tool can use it too.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/IO/README.md)

<br><br>
