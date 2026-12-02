# CE_Async

Generic asynchronous work: run a function on a worker thread and bring its result back to the main thread. It knows
nothing about files or the GPU: `CE_IO` (`AsyncFileReader`) and `CE_Core` (`Application`) build on top of it.

Umbrella: `<CelestialEngine/Async/Async.hpp>`.

## Contents

| Header | What it offers |
|--------|----------------|
| `Async/Job/JobSystem.hpp` | `JobSystem(workerCount, MainThreadQueue&)`: fixed workers and a priority queue (arrival order within a priority). `Submit(priority, work, completion)` runs `work` on a worker and posts `completion` to the main thread's queue; `Pause` / `Resume`, `GetPendingCount`. Neither copyable nor movable. |
| `Async/Job/JobHandle.hpp` | The job `Submit` returns, move-only. Destroying it, assigning another handle over it or calling `Cancel` cancels the job through its `std::stop_source`: if it has not started it never starts, if it has finished its completion is not called. |
| `Async/Job/JobPriority.hpp` | `Low`, `Normal`, `High`, formattable with `std::format`. |
| `Async/MainThread/MainThreadQueue.hpp` | `Post(task, stopToken)` from any thread; `Drain()` on the main thread runs what it finds, in order, and skips the tasks whose token is stopped. What a task posts during `Drain` runs at the next `Drain`. |

## Usage rules

- The **work** runs on a worker: do not capture `this` or references to main-thread objects, which may be destroyed
  while the job runs. The **completion** runs on the main thread and may capture `this`: the handle the object keeps
  cancels it before it can run.
- Callbacks are `std::function` (libc++ has no `std::move_only_function` yet), so what they capture must be copyable.
- The `MainThreadQueue` must outlive the `JobSystem`s that post to it: declare it before them.
- In the engine the queue belongs to the `Application`, which drains it at the start of every `Tick`.

## Dependencies

PUBLIC `CE_Config`, `CE_Define`, `CE_Types`; PRIVATE `Threads::Threads`, `CE_Internal`. No spdlog and no IO: that is
what lets `CE_IO` build on this module.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/Async/README.md)

<br><br>
