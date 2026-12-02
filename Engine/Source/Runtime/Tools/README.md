# CE_Tools

The engine's logging, on spdlog.

Umbrella: `<CelestialEngine/Tools/Tools.hpp>`.

## Contents

`Tools/Log/Log.hpp`: `Log::Init`, `Log::Shutdown`, `GetCoreLogger` / `GetClientLogger`, `LogCoreCritical`. The macros
that write are in `CE_Define` (`Log.hpp`, `CoreLog.hpp`).

## Behaviour

- Two loggers, **core** (engine) and **client** (application).
- `main()` calls `Log::Init(name)` with `CE_APPLICATION_NAME`. In Dist, CRITICAL goes to stderr and to a file of the
  application: `~/Library/Logs/<app>/<app>.log` on macOS, `%LOCALAPPDATA%/<app>/Logs/` on Windows,
  `$XDG_STATE_HOME/<app>/` on Linux.
- `Log::Init()` with no name (what the tests call) writes to stderr only. So does an unusable name (empty, `.`, `..`,
  or containing `/ \ : "`).
- The first `Init` wins: later calls do not change the loggers.

## Dependencies

PUBLIC `CE_Config`, `CE_Define`, spdlog; PRIVATE `CE_Internal`.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/Tools/README.md)

<br><br>
