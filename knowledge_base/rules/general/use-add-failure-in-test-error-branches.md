---
name: pdfium/use-add-failure-in-test-error-branches
description: When handling unexpected error branches or early exits in tests, record failures using ADD_FAILURE() directly instead of silently skipping or redundantly calling EXPECT_TRUE/FALSE.
rubric: correctness
severity: should_fix
---

**Rule.** Inside test helper functions, error-handling branches, and loops
(`continue` / early `return`), record failures using `ADD_FAILURE()` (with
diagnostic stream messages) rather than silently returning/continuing without
reporting a failure, or redundantly re-evaluating the failed condition using
`EXPECT_TRUE()` or `EXPECT_FALSE()`.

**Why.** Silently skipping execution via `return` or `continue` upon an
unexpected API failure prevents crashes on subsequent statements but allows
tests to falsely pass. Conversely, calling `EXPECT_TRUE(cond)` or
`EXPECT_FALSE(cond)` inside an `if (!cond)` branch redundantly re-evaluates a
known condition and obscures intent. Calling `ADD_FAILURE()` directly registers
the failure cleanly while allowing graceful early exits or loop continuations.

## Examples

Bad:

```cpp
// Variant 1: Silently continuing/returning on failure
for (int i = 0; i < char_count; ++i) {
  double left, right, bottom, top;
  if (!FPDFText_GetCharBox(text_page.get(), i, &left, &right, &bottom, &top)) {
    continue;  // Silently skips without reporting test failure.
  }
  EXPECT_GT(right, left);
}

// Variant 2: Redundantly calling EXPECT_TRUE inside error branch
if (!form_fill_env) {
  EXPECT_TRUE(form_fill_env);
  return std::nullopt;
}
```

Good:

```cpp
// Variant 1: Explicit ADD_FAILURE() before continue/return
for (int i = 0; i < char_count; ++i) {
  double left, right, bottom, top;
  if (!FPDFText_GetCharBox(text_page.get(), i, &left, &right, &bottom, &top)) {
    ADD_FAILURE() << "FPDFText_GetCharBox failed for char " << i;
    continue;
  }
  EXPECT_GT(right, left);
}

// Variant 2: Direct ADD_FAILURE() without redundant condition check
if (!form_fill_env) {
  ADD_FAILURE() << "Failed to obtain FormFillEnvironment";
  return std::nullopt;
}
```
