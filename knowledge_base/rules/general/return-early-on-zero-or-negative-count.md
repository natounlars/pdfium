---
name: pdfium/return-early-on-zero-or-negative-count
description: When validating a signed item count before allocating, reserving container capacity, or processing items, check <= 0 to exit early on zero count
rubric: readability
severity: nit
---

**Rule.** When validating a signed element count or length before populating a
container, reserving capacity, or iterating over items, check <= 0 rather than <
0 in early-exit conditions. Ensure zero-count cases return or break immediately
rather than proceeding to redundant capacity reservations and empty iteration
loops.

**Why.** APIs that return signed item counts typically use negative values for
errors and zero for empty results. Checking <= 0 exits immediately when there
are no items to process, avoiding redundant container allocations or capacity
reservations and skipping loop setup overhead.

## Examples

Bad:

```cpp
int32_t run_count = ubidi_countRuns(line_bidi.get(), &status);
if (U_FAILURE(status) || run_count < 0) {
  return runs;
}
runs.reserve(run_count);
for (int32_t i = 0; i < run_count; ++i) {
  // ...
}
```

Good:

```cpp
int32_t run_count = ubidi_countRuns(line_bidi.get(), &status);
if (U_FAILURE(status) || run_count <= 0) {
  return runs;
}
runs.reserve(run_count);
for (int32_t i = 0; i < run_count; ++i) {
  // ...
}
```
