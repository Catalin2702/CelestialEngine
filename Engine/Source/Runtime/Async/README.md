# CE_Async

Lavoro asincrono generico: eseguire una funzione su un thread di lavoro e riportarne il risultato sul thread principale.
Non conosce né file né GPU: `CE_IO` (`AsyncFileReader`) e `CE_Core` (`Application`) ci costruiscono sopra.

Umbrella: `<CelestialEngine/Async/Async.hpp>`.

## Contenuto

| Header | Cosa offre |
|--------|------------|
| `Async/Job/JobSystem.hpp` | `JobSystem(workerCount, MainThreadQueue&)`: worker fissi e una coda a priorità (a pari priorità, ordine d'arrivo). `Submit(priority, work, completion)` esegue `work` su un worker e posta `completion` sulla coda del thread principale; `Pause` / `Resume`, `GetPendingCount`. Non copiabile né spostabile. |
| `Async/Job/JobHandle.hpp` | Il job restituito da `Submit`, move-only. Distruggerlo, assegnarci sopra un altro handle o chiamare `Cancel` cancella il job attraverso il suo `std::stop_source`: se non è ancora partito non parte, se ha finito il completamento non viene chiamato. |
| `Async/Job/JobPriority.hpp` | `Low`, `Normal`, `High`, formattabili con `std::format`. |
| `Async/MainThread/MainThreadQueue.hpp` | `Post(task, stopToken)` da qualunque thread; `Drain()` sul thread principale esegue in ordine quello che trova e salta i task il cui token è fermato. Quello che un task posta durante `Drain` gira al `Drain` successivo. |

## Regole d'uso

- Il **lavoro** gira su un worker: non catturare `this` né riferimenti a oggetti del thread principale, perché possono
  essere distrutti mentre il job è in corso. Il **completamento** gira sul thread principale e può catturare `this`:
  l'handle che l'oggetto tiene lo cancella prima che possa girare.
- I callback sono `std::function` (libc++ non ha ancora `std::move_only_function`), quindi quello che catturano deve
  essere copiabile.
- La `MainThreadQueue` deve sopravvivere ai `JobSystem` che ci postano: dichiararla prima di loro.
- Nell'engine la coda è dell'`Application`, che la svuota all'inizio di ogni `Tick`.

## Dipendenze

PUBLIC `CE_Config`, `CE_Define`, `CE_Types`; PRIVATE `Threads::Threads`, `CE_Internal`. Niente spdlog e niente IO: per
questo `CE_IO` può appoggiarsi a questo modulo.

---

← [README principale](../../../../README.md) · [Test del modulo](../../../../Engine/Tests/Runtime/Async/README.md)
