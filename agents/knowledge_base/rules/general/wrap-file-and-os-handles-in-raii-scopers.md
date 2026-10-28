---
name: pdfium/wrap-file-and-os-handles-in-raii-scopers
description: When acquiring raw file pointers, file descriptors, or OS handles, wrap them in RAII scoper types rather than manual cleanup calls
rubric: safety
severity: should_fix
---

**Rule.** Wrap raw file pointers (`FILE*`), POSIX file descriptors (`int`), and
Windows OS handles (`HANDLE`) in RAII scoper types (such as
`pdfium::ScopedFILE`, `pdfium::ScopedFD`, `pdfium::ScopedHandle`, or
`std::unique_ptr` with custom deleters) immediately upon acquisition. Do not
rely on manual cleanup functions like `fclose()`, `close()`, or `CloseHandle()`.

**Why.** Manual cleanup functions are easily bypassed if a function returns
early, throws an exception, or aborts via a GoogleTest assertion failure (e.g.,
`ASSERT_TRUE` or `ASSERT_EQ`) before reaching the explicit cleanup call. RAII
scoper types guarantee deterministic resource cleanup on scope exit across
normal execution and early test failures, preventing file descriptor leaks and
dangling file locks.

## Examples

Bad:

```cpp
FILE* f = tmpfile();
ASSERT_TRUE(f);
// If an assertion fails here, f is leaked and never closed.
ASSERT_EQ(fwrite("test", 1, 4, f), 4u);
fclose(f);
```

Good:

```cpp
pdfium::ScopedFILE scoped_f(tmpfile());
FILE* f = scoped_f.get();
ASSERT_TRUE(f);
// File is automatically closed upon scope exit even if assertions fail.
ASSERT_EQ(fwrite("test", 1, 4, f), 4u);
```
