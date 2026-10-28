---
name: pdfium/use-raii-restorers-for-scoped-state
description: When temporarily modifying variables, state, or global hooks in code or tests, use RAII restorers like AutoRestorer or scoped helpers instead of manual resets
rubric: design
severity: should_fix
---

**Rule.** When temporarily modifying member variables, state flags, recursion
depths, or global environment hooks (such as time, timezone, or locale setters
in library code or test fixtures), use RAII restorers (such as
fxcrt::AutoRestorer<T>, ScopedTimeFunction, ScopedLocaltimeFunction,
ScopedSetTZ, ScopedLocale, or FakeTimeTest fixtures) instead of manual set/reset
pairs or cleanup calls at the end of a block.

**Why.** Manual state restoration is error-prone because early returns,
branching, or test assertion failures (ASSERT_*) bypass manual cleanup calls,
leaving modified state behind to cause side effects or flaky test failures. RAII
scoped helpers guarantee automatic restoration upon scope exit regardless of how
the block or test exits.

## Examples

Bad:

```cpp
// Bad: Manual reset calls are bypassed if ASSERT_* fails or an early return occurs.
FSDK_SetTimeFunction(FakeTime);
FSDK_SetLocaltimeFunction(FakeLocaltime);
ScopedFPDFDocument doc(FPDF_CreateNewDocument());
ASSERT_TRUE(doc);
FSDK_SetTimeFunction(nullptr);
FSDK_SetLocaltimeFunction(nullptr);

// Bad: Manual variable restoration is vulnerable to early returns.
bool old_busy = busy_;
busy_ = true;
if (!ProcessEvents()) {
  busy_ = old_busy;
  return false;
}
busy_ = old_busy;
```

Good:

```cpp
// Good: Scoped RAII helpers guarantee restoration on any exit path or test failure.
ScopedTimeFunction time_scope(FakeTime);
ScopedLocaltimeFunction localtime_scope(FakeLocaltime);
ScopedFPDFDocument doc(FPDF_CreateNewDocument());
ASSERT_TRUE(doc);

// Good: AutoRestorer safely restores the original value upon leaving scope.
AutoRestorer<bool> restorer(&busy_);
busy_ = true;
if (!ProcessEvents()) {
  return false;
}
```
