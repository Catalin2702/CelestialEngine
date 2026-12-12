# `CE_IO` tests

Executable `CE_TestsIO`, CTest test `IOTests`, label `Engine;IO`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L IO
./.exclude/build/clang/Out/Debug/Tests/CE_TestsIO --gtest_filter='<Suite>.*'
```

The tests mount a temporary folder with `FileSystem::Mount` and never call `Initialize`: it would mount the user's real
folders (`~/Library/Application Support`, `~/Library/Caches`).

| File | What it covers |
|------|----------------|
| `src/IOHeadersTests.cpp` | The umbrella exposes `FileSystem`, `VirtualPath` and `AsyncFileReader`. |
| `src/IO/FileSystem/VirtualPathTests.cpp` | Parsing and composing virtual paths, with no disk. |
| `src/IO/FileSystem/FileSystemTests.cpp` | Reading and writing on a temporary folder mounted for each test. Errors come back as values (missing mount folder, unknown mount, missing file or folder). `ReadByteRange` returns the bytes asked for, cut to the file's end and empty past it, and tells a missing file from a folder. A write replaces the file with no leftovers. A read-only mount and a path escaping the mount are refused. |
| `src/IO/Async/AsyncFileReaderTests.cpp` | `ReadBytes`: the bytes reach the completion on the thread that drains the `MainThreadQueue`. A missing file gives `NotFound`. The path is copied, so the caller's string may change right away. Priority is respected, and a cancelled job never calls its completion. `ReadText` delivers the file as a string, or `NotFound`. `co_await AsyncReadBytes` / `AsyncReadText` deliver the same results; the awaitable copies the path, so the string may change between the call and the `co_await`; a cancelled task cancels its read. `DeferReadBytes(...).Then(jobs, ...)` hands the bytes to a step on another job system and delivers the step's result; a missing file gives `NotFound` and skips the step; the chain copies the path; `DeferReadText` delivers the text; `DeferReadByteRange` those bytes, or `NotFound`. |

---

← [All tests](../../README.md) · [`CE_IO` module](../../../Source/Runtime/IO/README.md)

<br><br>
