---
name: pdfium/avoid-thread-local-and-multithreading-assumptions
description: When adding internal state, test helpers, or scoped failure injectors, do not use thread_local storage, atomic synchronization, or multithreading assumptions
rubric: design
severity: should_fix
---

**Rule.** Do not use `thread_local` storage duration, atomic synchronization
(`std::atomic`), mutexes, or thread-specific isolation comments when
implementing PDFium components, test helpers, mock overrides, or scoped failure
injection state. Manage state using standard local, member, or file-static
variables.

**Why.** PDFium operates as a single-threaded library and its test suites run
synchronously on a single thread per process. Introducing `thread_local`
storage, atomic variables, or multithreading synchronization adds unnecessary
complexity, runtime overhead, and misleading comments about concurrency
guarantees that PDFium does not provide.

## Examples

Bad:

```cpp
// Test hook or helper using unnecessary thread_local, atomics, and thread comments:
// Header: Only one instance may exist at a time on a given thread.
thread_local std::atomic<bool> g_fail_next_allocation{false};
thread_local FailNextAllocationState g_fail_next_allocation_state;
```

Good:

```cpp
// Simple file-static state and comments for single-threaded execution:
// Header: Only one instance may exist at a time.
bool g_fail_next_allocation = false;
FailNextAllocationState g_fail_next_allocation_state;
```
