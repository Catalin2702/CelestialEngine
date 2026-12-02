# CE_Utility

Generic helpers. It knows no window, graphics API or ImGui, so any target can link it, a tool too.

Umbrella: `<CelestialEngine/Utility/Utility.hpp>`.

## Contents

| Header | What it offers |
|--------|----------------|
| `Utility/Delegate/Delegate.hpp` | `Delegate`: a reference to a free function or to a method of an instance, with no allocation. |
| `Utility/Delegate/Dispatcher.hpp` | `UnicastDispatcher` (one listener), `CallbackDispatcher` (one listener that returns a value), `MulticastDispatcher` (many listeners, with `Subscription`). |
| `Utility/Manipulation/String.hpp` | String functions (`ToLowerCase`, ...). |
| `Utility/Range/Enumerate.hpp` | `Enumerate`: index and element in a range-for. |
| `Utility/Time/Chronometer.hpp` | `Chronometer`: measures the time from its construction to `Stop`. |

## Usage rules

`Dispatcher.hpp` is a public header with template code: its log messages go through `Utility::Detail`, defined in a
`.cpp`, because `CE_CORE_*` do not exist outside the engine.

## Dependencies

PUBLIC `CE_Config`, `CE_Define`, `CE_Tools`, `CE_Types`; PRIVATE `CE_Internal`.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/Utility/README.md)

<br><br>
