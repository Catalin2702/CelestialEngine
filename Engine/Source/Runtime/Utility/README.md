# CE_Utility

Strumenti generici. Non conosce finestre, API grafiche o ImGui, quindi lo può linkare qualunque target, anche uno
strumento.

Umbrella: `<CelestialEngine/Utility/Utility.hpp>`.

## Contenuto

| Header | Cosa offre |
|--------|------------|
| `Utility/Delegate/Delegate.hpp` | `Delegate`: un riferimento a una funzione libera o a un metodo di un'istanza, senza allocazioni. |
| `Utility/Delegate/Dispatcher.hpp` | `UnicastDispatcher` (un ascoltatore), `CallbackDispatcher` (un ascoltatore che restituisce un valore), `MulticastDispatcher` (tanti ascoltatori, con `Subscription`). |
| `Utility/Manipulation/String.hpp` | Funzioni sulle stringhe (`ToLowerCase`, ...). |
| `Utility/Range/Enumerate.hpp` | `Enumerate`: indice ed elemento in un range-for. |
| `Utility/Time/Chronometer.hpp` | `Chronometer`: misura il tempo trascorso dalla costruzione allo `Stop`. |

## Regole d'uso

`Dispatcher.hpp` è un header pubblico con codice template: i messaggi di log passano da `Utility::Detail`, definito in
un `.cpp`, perché i `CE_CORE_*` non esistono fuori dall'engine.

## Dipendenze

PUBLIC `CE_Config`, `CE_Define`, `CE_Tools`, `CE_Types`; PRIVATE `CE_Internal`.

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/Utility/README.md)
