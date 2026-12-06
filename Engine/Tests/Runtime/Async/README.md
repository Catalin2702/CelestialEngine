# `CE_Async` tests

Executable `CE_TestsAsync`, CTest test `AsyncTests`, label `Engine;Async`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L Async
./.exclude/build/clang/Out/Debug/Tests/CE_TestsAsync --gtest_filter='<Suite>.*'
```

All without GPU or windows, on real threads.

| File | What it covers |
|------|----------------|
| `src/AsyncHeadersTests.cpp` | The umbrella exposes the whole module (`Chain`, and `WhenAll`'s return type, included) and pulls in neither IO nor spdlog. `JobHandle` and `Task` are move-only (and nothrow-movable); `Chain` is copyable; `JobSystem`, `MainThreadQueue`, `TaskScope` and `Awaiter` can be neither copied nor moved. |
| `src/Async/Chain/ChainTests.cpp` | On two job systems of one worker each (the reader and the compute workers). Building `Defer(...).Then(...)` starts nothing. The steps run in order, each on its own system's worker, and the value reaches the draining thread; three steps post once, with no `Drain` in between. A step may change the value's type. An error skips every `Then`; a step returning a failed `expected` stops the later ones (`and_then`); `Catch` recovers and the chain goes on; a value skips `Catch`. Cancellation before the first step (nothing runs), during a step (the next one never reaches the other system's queue), after the steps (the completion is skipped), and by destroying the handle. `co_await` on a chain resumes once, in one `Drain`; a cancelled task cancels the chain. |
| `src/Async/Chain/WhenAllTests.cpp` | On three workers. The results come in the order given, not in the order the chains finished; building `WhenAll` starts nothing; one failing chain does not stop the others; the whole group posts once; one `Cancel` skips every chain; `co_await WhenAll(...)`. |
| `src/Async/Coroutine/TaskTests.cpp` | With no job system: a hand-made awaiter stops the coroutine and the test resumes it. The body runs at once up to its first `co_await`; after the resume it ends, its locals are destroyed and the frame stays the task's until it is cancelled. A coroutine with no `co_await` is done when the call returns. `Cancel` and the destructor destroy a waiting coroutine without running the rest of the body. Move, and move assignment cancelling the old coroutine. A value parameter outlives the caller's string. |
| `src/Async/Coroutine/AwaiterTests.cpp` | With a fake operation whose completion the test calls: the operation starts only when awaited, the completion's value is the `co_await`'s, `void` works, two awaits run in order. With `JobSystem::Run`: the work runs on a worker and the body on the draining thread; nothing resumes before a `Drain`; `void` work and two chained jobs; `Cancel` before the work skips it, after the work skips the resume. |
| `src/Async/Coroutine/TaskScopeTests.cpp` | Whether a frame still exists is read from a `std::shared_ptr` parameter (parameters live until the frame goes). A waiting task is kept; a finished one leaves and its frame is freed at once; one already finished when spawned is freed by `Spawn`. Tasks finishing out of order all leave from the right slot. `CancelAll` and the destructor destroy every task. A task may spawn into its own scope and finish before its child. With a real job: the `Drain` finishes the task and it leaves; `CancelAll` on a task waiting for a finished job skips its resume. |
| `src/Async/Job/JobHandleTests.cpp` | A default-constructed handle is not valid. `JobPriority`'s names and order. |
| `src/Async/MainThread/MainThreadQueueTests.cpp` | `Drain` runs each task once, in order, on the draining thread. It skips stopped tokens, even those stopped by a task of the same `Drain`. What a task posts runs at the next `Drain`. The destructor calls nothing. |
| `src/Async/Job/JobSystemTests.cpp` | Delivery of a result and of `void`. The work runs on a worker, the completion on the `Drain` thread, once. `Submit` from inside a completion. Priority first, then arrival order (C B D A). `Pause` / `Resume`. Cancellation before, during and after the work: with `Cancel`, or by destroying, moving or reassigning the handle. The destructor drops the waiting jobs and waits for the running one. A load test (4 workers, 64 jobs) checks that every job runs exactly once. |

The priority order is checked with one paused worker: so every job is queued before the first one starts.

---

← [All tests](../../README.md) · [`CE_Async` module](../../../Source/Runtime/Async/README.md)

<br><br>
