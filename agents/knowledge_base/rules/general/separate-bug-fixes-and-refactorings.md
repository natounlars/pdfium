---
name: pdfium/separate-bug-fixes-and-refactorings
description: When submitting refactorings, cleanups, or feature changes, do not combine unrelated functional bug fixes or behavior changes; separate them into dedicated CLs with tests.
rubric: change_scope
severity: should_fix
---

**Rule.** Do not combine unrelated functional bug fixes or behavior changes into
mechanical refactoring, test cleanup, or feature CLs. Extract and isolate bug
fixes and refactorings into separate, dedicated CLs accompanied by appropriate
unit or regression tests.

**Why.** Mixing unrelated functional behavior changes or bug fixes into broad
refactoring or cleanup CLs obscures regressions, complicates code review, and
prevents dedicated test coverage for the fix.

## Examples

Bad:

```cpp
// In a CL performing mechanical refactoring or test cleanup:
// Unrelated drive-by functional fix mixed into the refactoring diff:
if (++i >= iLen) {
  return WideString();
}
```

Good:

```cpp
// Keep the refactoring CL purely mechanical:
if (++i >= iLen)
  break;

// Extract the functional bug fix into its own dedicated CL with test coverage.
```
