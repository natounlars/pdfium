---
name: pdfium/shift-rolling-loop-history-at-iteration-start
description: When tracking rolling history state across loop iterations with continue statements, shift history variables at iteration start instead of before each continue
rubric: design
severity: should_fix
---

**Rule.** When tracking rolling history state (such as previous items or rows)
across loop iterations that contain continue statements, declare the current
item variable outside the loop and shift history variables at the top of the
loop before reading the new item. Avoid duplicating history shift assignments
before each continue statement and at the loop tail.

**Why.** Advancing rolling history at the start of each iteration centralizes
the state transition in a single place. This avoids repetitive assignment
boilerplate across early continue branches and prevents subtle bugs where an
iteration branch forgets to update historical state.

## Examples

Bad:

```cpp
for (uint32_t h = 0; h < height; ++h) {
  pdfium::span<uint8_t> row_write = image->GetLine(h);
  if (ShouldSkipRow(h)) {
    row_prev2 = row_prev1;
    row_prev1 = row_write;
    continue;
  }
  ProcessRow(row_write, row_prev1, row_prev2);
  row_prev2 = row_prev1;
  row_prev1 = row_write;
}
```

Good:

```cpp
pdfium::span<uint8_t> row_write;
for (uint32_t h = 0; h < height; ++h) {
  row_prev2 = row_prev1;
  row_prev1 = row_write;
  row_write = image->GetLine(h);
  if (ShouldSkipRow(h)) {
    continue;
  }
  ProcessRow(row_write, row_prev1, row_prev2);
}
```
