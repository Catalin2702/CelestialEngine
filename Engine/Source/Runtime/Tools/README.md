# CE_Tools

Il logging dell'engine, su spdlog.

Umbrella: `<CelestialEngine/Tools/Tools.hpp>`.

## Contenuto

`Tools/Log/Log.hpp`: `Log::Init`, `Log::Shutdown`, `GetCoreLogger` / `GetClientLogger`, `LogCoreCritical`. Le macro per
scrivere sono in `CE_Define` (`Log.hpp`, `CoreLog.hpp`).

## Comportamento

- Due logger, **core** (engine) e **client** (applicazione).
- `Log::Init(name)` lo chiama `main()` con `CE_APPLICATION_NAME`. In Dist i CRITICAL vanno su stderr e in un file
  dell'applicazione: `~/Library/Logs/<app>/<app>.log` su macOS, `%LOCALAPPDATA%/<app>/Logs/` su Windows,
  `$XDG_STATE_HOME/<app>/` su Linux.
- `Log::Init()` senza nome (quello che chiamano i test) scrive solo su stderr. Lo stesso vale per un nome inutilizzabile
  (vuoto, `.`, `..`, o con `/ \ : "`).
- Vince il primo `Init`: le chiamate successive non cambiano i logger.

## Dipendenze

PUBLIC `CE_Config`, `CE_Define`, spdlog; PRIVATE `CE_Internal`.

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/Tools/README.md)
