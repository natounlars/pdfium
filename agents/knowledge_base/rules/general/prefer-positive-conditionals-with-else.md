---
name: pdfium/prefer-positive-conditionals-with-else
description: When writing `if-else` statements, `#if`/`#else` preprocessor directives, or ternary operators with both branches present, prefer positive conditions over negated checks
rubric: readability
severity: should_fix
---

**Rule.** When writing two-branch conditional constructs where both branches are
kept—such as `if`/`else` statements, `#if`/`#else` (or `#elif`) preprocessor
directives, and ternary operators (`? :`)—test the positive (affirmative)
condition (e.g. `if (condition)`) rather than a negated condition (`if
(!condition)` or `condition == false`). Structure the branches so the
affirmative case is handled in the primary (`if`) branch and the false case in
the `else` branch. Avoid negated conditions with `else` branches unless
structuring an early-exit guard clause that eliminates the `else` block
entirely.

**Why.** Affirmative condition checks are more intuitive to read and reason
about than inverted logic. Using a negated condition in a two-branch construct
forces readers to interpret the `else` block as a double negative, increasing
cognitive load and disrupting natural yes/no control flow.

## Examples

Bad:

```cpp
// Preprocessor directive with negated condition and #else branch:
#if !defined(PDF_USE_PARTITION_ALLOC)
#error "File compiled under wrong build option."
#else
#include "partition_alloc/partition_alloc.h"
#endif

// If-else statement with inverted condition check:
if (!is_valid) {
  HandleFallback();
} else {
  ProcessValidData();
}

// Ternary operator with negated condition:
const char* suffix = !fuzzy ? "default" : "fuzzy";
```

Good:

```cpp
// Preprocessor directive with positive condition:
#if defined(PDF_USE_PARTITION_ALLOC)
#include "partition_alloc/partition_alloc.h"
#else
#error "File compiled under wrong build option."
#endif

// If-else statement with affirmative condition check:
if (is_valid) {
  ProcessValidData();
} else {
  HandleFallback();
}

// Ternary operator with positive condition:
const char* suffix = fuzzy ? "fuzzy" : "default";
```
