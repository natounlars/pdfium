---
name: pdfium/store-repeated-index-calculation-in-local-variable
description: When an index or boundary offset expression is used repeatedly, evaluate it into a local const variable and reuse it across conditions, subscripts, and mutations
rubric: readability
severity: should_fix
---

**Rule.** When an index or boundary offset expression (such as `size() - 1`,
`GetLength() - 1`, or `offset + count`) is used across multiple statements,
evaluate it once and store the result in a local `const` variable. Additionally,
when a local index variable has already been calculated from container size,
reuse that variable in subsequent condition or bounds checks (e.g., `last_idx >
0` instead of `str.GetLength() > 1`) rather than re-evaluating `.size()`,
`.length()`, or `.GetLength()` accessors and repeating size arithmetic.

**Why.** Recomputing identical index expressions or re-evaluating container size
in surrounding conditions introduces visual noise, duplicates computation, and
creates maintenance hazards if boundaries change. Storing and reusing a single
evaluated index ensures consistency across bounds checks, container
subscripting, and mutation calls (such as `.Delete()` or `.erase()`).

## Examples

Bad:

```cpp
// Redundant recomputation across subscripts and mutations:
if (str.GetLength() >= 2 && str[str.GetLength() - 1] == ' ') {
  temp_text_buf_.Delete(str.GetLength() - 1, 1);
  temp_char_list_.erase(temp_char_list_.begin() + str.GetLength() - 1);
}

// Re-evaluating container size when local index is already available:
const size_t last_idx = str.GetLength() - 1;
if (has_prefix && str.GetLength() > 1 && str[last_idx] == ' ') {
  str.Delete(last_idx);
}
```

Good:

```cpp
// Evaluate once and reuse across conditions, subscripts, and mutations:
const size_t last_idx = str.GetLength() - 1;
if (last_idx > 0 && str[last_idx] == ' ') {
  temp_text_buf_.Delete(last_idx, 1);
  temp_char_list_.erase(temp_char_list_.begin() + last_idx);
}

// Reuse precomputed index in bounds check:
const size_t last_idx = str.GetLength() - 1;
if (has_prefix && last_idx > 0 && str[last_idx] == ' ') {
  str.Delete(last_idx);
}
```
