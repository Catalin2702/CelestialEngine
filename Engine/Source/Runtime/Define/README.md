# CE_Define

The macros every module may use. An `INTERFACE` library that links only `CE_Config`, so it names no type of another
module.

Umbrella: `<CelestialEngine/Define/Define.hpp>`.

## Contents

| Header | What it offers |
|--------|----------------|
| `Define/Config.hpp` | Platform and configuration: `CE_PLATFORM_MACOS` / `_WINDOWS` / `_LINUX`, `CE_DEBUG` / `CE_RELEASE` / `CE_DIST`, the compiled backends (`CE_RENDER_*`, `CE_WINDOW_*`). |
| `Define/DynamicLinker.hpp` | `CE_API` and the per-module export macros (`CE_CORE_API`, `CE_RHI_API`, ...): `dllexport` / `dllimport` on Windows, `default` visibility elsewhere. |
| `Define/Bind.hpp` | `BIND_FN_NO_PARAMS`, `BIND_FN_ONE_PARAM`, `BIND_FN_ANY_PARAMS` and their `_ON` variants, which bind a method to an instance other than `this`. |
| `Define/Log.hpp` | `CE_TRACE` … `CE_CRITICAL`, the client logger. |
| `Define/CoreLog.hpp` | `CE_CORE_TRACE` … `CE_CORE_CRITICAL`, the engine logger. |

## Usage rules

- `CE_CORE_*` exist only where `CE_ENGINE_INTERNAL` is defined, that is in the targets linking `CE_Internal` (the engine
  modules, PRIVATE). Including `CoreLog.hpp` without it is an `#error`. So a public header never uses them in inline or
  template code: the message goes through a function defined in a `.cpp`.
- Levels kept: Debug all; Release WARN and above; Dist CRITICAL only. The rest is not compiled.
- Backends are checked with `CE_RENDER_*`, never with `CE_PLATFORM_*`: macOS does not mean "Metal compiled in".

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/Define/README.md)

<br><br>
