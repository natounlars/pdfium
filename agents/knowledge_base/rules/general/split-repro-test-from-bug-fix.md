---
name: pdfium/split-repro-test-from-bug-fix
description: When fixing bugs or modifying existing behavior, consider splitting baseline reproduction or characterization tests into a preparatory CL before landing the change
rubric: change_scope
severity: should_fix
---

**Rule.** When fixing a bug with a reproducible test case or modifying
pre-existing behavior, consider splitting the change into sequential CLs. First
submit a preparatory CL adding the baseline or reproduction test asserting
pre-existing behavior so CI passes, then submit the follow-up CL that changes
the implementation and updates test expectations to the new or corrected
behavior.

**Why.** Landing a baseline or reproduction test asserting pre-existing behavior
first proves that the test runs and passes in CI on the unmodified codebase,
establishes a clear baseline, and makes the subsequent CL clearly isolate and
demonstrate the exact behavioral change being introduced.

## Examples

Bad:

```cpp
// Single CL that both refactors logic / fixes a bug and adds tests asserting the new behavior:
TEST_F(FPDFFormFillEmbedderTest, HandlesKeyboardShortcuts) {
  // Directly asserts the modified/fixed behavior without establishing a baseline first.
  EXPECT_TRUE(ExecuteShortcutAction());
}
```

Good:

```cpp
// CL 1: Add a baseline/repro test asserting pre-existing behavior so CI passes:
TEST_F(FPDFFormFillEmbedderTest, HandlesKeyboardShortcuts) {
  // Asserts pre-existing or current buggy behavior on the unmodified codebase.
  EXPECT_FALSE(ExecuteShortcutAction());
}

// CL 2: Modify the behavior or fix the bug, updating test assertions:
TEST_F(FPDFFormFillEmbedderTest, HandlesKeyboardShortcuts) {
  EXPECT_TRUE(ExecuteShortcutAction());
}
```
