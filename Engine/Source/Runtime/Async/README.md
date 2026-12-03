# CE_Async

Generic asynchronous work: run a function on a worker thread and bring its result back to the main thread. It knows
nothing about files or the GPU: `CE_IO` (`AsyncFileReader`) and `CE_Core` (`Application`) build on top of it. On top
of the jobs, C++20 coroutines turn a chain of asynchronous steps into one function with a `co_await` per step.

Umbrella: `<CelestialEngine/Async/Async.hpp>`.

## Contents

| Header | What it offers |
|--------|----------------|
| `Async/Job/JobSystem.hpp` | `JobSystem(workerCount, MainThreadQueue&)`: fixed workers and a priority queue (arrival order within a priority). `Submit(priority, work, completion)` runs `work` on a worker and posts `completion` to the main thread's queue; `Pause` / `Resume`, `GetPendingCount`. Neither copyable nor movable. |
| `Async/Job/JobHandle.hpp` | The job `Submit` returns, move-only. Destroying it, assigning another handle over it or calling `Cancel` cancels the job through its `std::stop_source`: if it has not started it never starts, if it has finished its completion is not called. |
| `Async/Job/JobPriority.hpp` | `Low`, `Normal`, `High`, formattable with `std::format`. |
| `Async/Job/JobSystem.hpp` (`Run`) | `Run(priority, work)`: the job as something a coroutine awaits. `co_await jobs.Run(...)` runs `work` on a worker and is worth its result (nothing for a `void` work); the coroutine goes on in the `Drain` that delivers it. |
| `Async/Coroutine/Task.hpp` | The return type of a coroutine. The body starts at once, runs up to its first `co_await`, and every later part runs on the main thread, in a `Drain`. Move-only and owning, like a `JobHandle`: `Cancel` or the destructor destroys the coroutine's frame, which destroys the awaiter it waits on and so cancels that job. `IsValid`, `IsDone`. |
| `Async/Coroutine/TaskScope.hpp` | Structured concurrency, as `std::execution`'s `counting_scope`: `Spawn(task)` hands it any number of tasks, `CancelAll()` or the destructor cancels every one still running. A task that finishes leaves the scope at once (its final suspend tells the scope, which frees the frame by swap and pop), so the scope only holds running tasks. Neither copyable nor movable. |
| `Async/Coroutine/Awaiter.hpp` | `Awaiter<Result>{start}`: makes any operation of the shape "start with a completion, return a `JobHandle`" awaitable; `Run` and `IO::AsyncFileReader`'s awaitable reads are built on it. Starts the operation only when awaited; neither copyable nor movable. |
| `Async/MainThread/MainThreadQueue.hpp` | `Post(task, stopToken)` from any thread; `Drain()` on the main thread runs what it finds, in order, and skips the tasks whose token is stopped. What a task posts during `Drain` runs at the next `Drain`. |

## Usage rules

- The **work** runs on a worker: do not capture `this` or references to main-thread objects, which may be destroyed
  while the job runs. The **completion** runs on the main thread and may capture `this`: the handle the object keeps
  cancels it before it can run.
- Callbacks are `std::function` (libc++ has no `std::move_only_function` yet), so what they capture must be copyable.
- The `MainThreadQueue` must outlive the `JobSystem`s that post to it: declare it before them.
- In the engine the queue belongs to the `Application`, which drains it at the start of every `Tick`.
- A **coroutine's body** is main-thread code, and may use `this`: only the lambda given to `Run` goes to a worker, under
  the work's rules above. Slow work in the body itself blocks the frame.
- Every `co_await` that comes back to the main thread waits for the next `Drain`, so up to one frame.
- Take a coroutine's parameters **by value**: a reference parameter is read after the first `co_await`, when the
  caller's object may be gone. A method coroutine keeps `this`: an object keeps its tasks in a `TaskScope` member and
  cancels it before letting go of what the bodies use (a layer in `OnDetach`).
- Never cancel a task, or a scope, from inside one of its own coroutines: the frame would be destroyed while it runs.
- A coroutine that throws calls `std::terminate`: errors are values (`std::expected`, `std::optional`), as everywhere.

## Dependencies

PUBLIC `CE_Config`, `CE_Define`, `CE_Types`; PRIVATE `Threads::Threads`, `CE_Internal`. No spdlog and no IO: that is
what lets `CE_IO` build on this module.

---

← [Main README](../../../../README.md) · [Module tests](../../../../Engine/Tests/Runtime/Async/README.md)

<br><br>
