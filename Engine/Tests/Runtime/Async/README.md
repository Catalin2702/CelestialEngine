# Test di `CE_Async`

Eseguibile `CE_TestsAsync`, test CTest `AsyncTests`, label `Engine;Async`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Async
./.exclude/build/clang/Out/Debug/Tests/CE_TestsAsync --gtest_filter='<Suite>.*'
```

Tutti senza GPU né finestre, con thread veri.

| File | Cosa copre |
|------|------------|
| `src/AsyncHeadersTests.cpp` | L'umbrella espone tutto il modulo e non tira dentro né IO né spdlog. `JobHandle` è move-only; `JobSystem` e `MainThreadQueue` non si copiano né si spostano. |
| `src/Async/Job/JobHandleTests.cpp` | Un handle costruito vuoto non è valido. Nomi e ordine di `JobPriority`. |
| `src/Async/MainThread/MainThreadQueueTests.cpp` | `Drain` esegue ogni task una volta, in ordine, sul thread che svuota. Salta i token fermati, anche quelli fermati da un task dello stesso `Drain`. Quello che un task posta gira al `Drain` successivo. Il distruttore non chiama niente. |
| `src/Async/Job/JobSystemTests.cpp` | Consegna di un risultato e di `void`. Il lavoro gira su un worker, il completamento sul thread di `Drain`, una volta sola. `Submit` da dentro un completamento. Ordine per priorità e poi d'arrivo (C B D A). `Pause` / `Resume`. Cancellazione prima, durante e dopo il lavoro: con `Cancel`, distruggendo l'handle, spostandolo o riassegnandolo. Il distruttore scarta i job in attesa e aspetta quello in corso. Un test di carico (4 worker, 64 job) controlla che ogni job giri una volta sola. |

L'ordine per priorità si verifica con un solo worker tenuto in pausa: così tutti i job sono in coda prima che il primo
parta.

---

← [Tutti i test](../../README.md) · [Modulo `CE_Async`](../../../Source/Runtime/Async/README.md)
