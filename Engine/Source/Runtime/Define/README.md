# CE_Define

Le macro che ogni modulo può usare. È una libreria `INTERFACE` che linka solo `CE_Config`, quindi non nomina nessun
tipo di un altro modulo.

Umbrella: `<CelestialEngine/Define/Define.hpp>`.

## Contenuto

| Header | Cosa offre |
|--------|------------|
| `Define/Config.hpp` | Piattaforma e configurazione: `CE_PLATFORM_MACOS` / `_WINDOWS` / `_LINUX`, `CE_DEBUG` / `CE_RELEASE` / `CE_DIST`, i backend compilati (`CE_RENDER_*`, `CE_WINDOW_*`). |
| `Define/DynamicLinker.hpp` | `CE_API` e le macro di export per modulo (`CE_CORE_API`, `CE_RHI_API`, ...): `dllexport` / `dllimport` su Windows, visibilità `default` altrove. |
| `Define/Bind.hpp` | `BIND_FN_NO_PARAMS`, `BIND_FN_ONE_PARAM`, `BIND_FN_ANY_PARAMS` e le varianti `_ON`, che legano un metodo a un'istanza diversa da `this`. |
| `Define/Log.hpp` | `CE_TRACE` … `CE_CRITICAL`, il logger del client. |
| `Define/CoreLog.hpp` | `CE_CORE_TRACE` … `CE_CORE_CRITICAL`, il logger dell'engine. |

## Regole d'uso

- I `CE_CORE_*` esistono solo dove è definito `CE_ENGINE_INTERNAL`, cioè nei target che linkano `CE_Internal` (i moduli
  dell'engine, PRIVATE). Includere `CoreLog.hpp` senza è un `#error`. Per questo un header pubblico non li usa nel codice
  inline o template: il messaggio passa da una funzione definita in un `.cpp`.
- Livelli tenuti: Debug tutti; Release da WARN in su; Dist solo CRITICAL. Il resto non viene compilato.
- I backend si controllano con `CE_RENDER_*`, mai con `CE_PLATFORM_*`: macOS non vuol dire "Metal compilato".

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/Define/README.md)
