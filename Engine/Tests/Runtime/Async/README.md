# `CE_Async` tests

Executable `CE_TestsAsync`, CTest test `AsyncTests`, label `Engine;Async`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Async
./.exclude/build/clang/Out/Debug/Tests/CE_TestsAsync --gtest_filter='<Suite>.*'
```

All without GPU or windows, on real threads.

| File | What it covers |
|------|----------------|
| `src/AsyncHeadersTests.cpp` | The umbrella exposes the whole module and pulls in neither IO nor spdlog. `JobHandle` is move-only; `JobSystem` and `MainThreadQueue` can be neither copied nor moved. |
| `src/Async/Job/JobHandleTests.cpp` | A default-constructed handle is not valid. `JobPriority`'s names and order. |
| `src/Async/MainThread/MainThreadQueueTests.cpp` | `Drain` runs each task once, in order, on the draining thread. It skips stopped tokens, even those stopped by a task of the same `Drain`. What a task posts runs at the next `Drain`. The destructor calls nothing. |
| `src/Async/Job/JobSystemTests.cpp` | Delivery of a result and of `void`. The work runs on a worker, the completion on the `Drain` thread, once. `Submit` from inside a completion. Priority first, then arrival order (C B D A). `Pause` / `Resume`. Cancellation before, during and after the work: with `Cancel`, or by destroying, moving or reassigning the handle. The destructor drops the waiting jobs and waits for the running one. A load test (4 workers, 64 jobs) checks that every job runs exactly once. |

The priority order is checked with one paused worker: so every job is queued before the first one starts.

---

← [All tests](../../README.md) · [`CE_Async` module](../../../Source/Runtime/Async/README.md)

<br><br>
