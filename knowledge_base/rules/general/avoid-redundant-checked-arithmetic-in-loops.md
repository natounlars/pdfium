---
name: pdfium/avoid-redundant-checked-arithmetic-in-loops
description: When performing arithmetic where prior checks or invariants guarantee safety, avoid redundant checked math in loops and document the safety proof in a comment
rubric: readability
severity: nit
---

**Rule.** Do not use checked arithmetic helpers (such as `pdfium::CheckAdd` or
`pdfium::CheckSub`) or checked numeric types (`FX_SAFE_*`,
`pdfium::CheckedNumeric`) inside performance-sensitive loops when prior bounds
checks, enclosing validation, or external library invariants already guarantee
that values cannot overflow. Use standard arithmetic operators in the loop body
and document the non-obvious safety invariant or bounds guarantee in a preceding
comment to explain why unchecked arithmetic is safe.

**Why.** Invoking checked arithmetic helpers or checked numeric wrappers inside
tight loops introduces unnecessary branching and runtime overhead on every
iteration when operands are already provably bounded. Documenting the safety
proof in a comment prevents future maintainers from questioning arithmetic
safety or re-introducing redundant runtime checks.

## Examples

Bad:

```cpp
// Redundant checked math inside a tight loop:
for (int32_t i = 0; i < run_count; ++i) {
  int32_t run_start = 0;
  int32_t run_length = 0;
  UBiDiDirection dir =
      ubidi_getVisualRun(line_bidi.get(), i, &run_start, &run_length);
  FX_SAFE_INT32 safe_start = pdfium::CheckAdd(run_start, line_start);
  runs.push_back({safe_start.ValueOrDie(), run_length, dir == UBIDI_RTL});
}

// Or unchecked arithmetic without documenting why overflow cannot occur:
for (int32_t i = 0; i < run_count; ++i) {
  int32_t run_start = 0;
  int32_t run_length = 0;
  UBiDiDirection dir =
      ubidi_getVisualRun(line_bidi.get(), i, &run_start, &run_length);
  runs.push_back({run_start + line_start, run_length, dir == UBIDI_RTL});
}
```

Good:

```cpp
// `safe_line_end` verified `line_start + line_length` before the loop;
// `ubidi_getVisualRun` guarantees `run_start` is strictly bounded by
// `line_length`. Therefore, `run_start + line_start` cannot overflow.
for (int32_t i = 0; i < run_count; ++i) {
  int32_t run_start = 0;
  int32_t run_length = 0;
  UBiDiDirection dir =
      ubidi_getVisualRun(line_bidi.get(), i, &run_start, &run_length);
  runs.push_back({run_start + line_start, run_length, dir == UBIDI_RTL});
}
```
