---
name: pdfium/avoid-skipping-loop-advancement-with-continue
description: When stepping buffer pointers, strides, or secondary indices inside loops, avoid early continue statements that skip essential per-iteration advancement logic
rubric: correctness
severity: blocking
---

**Rule.** Do not use 'continue' to exit an iteration early when required
per-iteration advancement (such as incrementing buffer pointers by pitch or
stride, stepping secondary iterators, or updating state counters) is located at
the bottom of the loop body. Structure conditional branches using if-else or
place the advancement logic where every iteration path is guaranteed to execute
it.

**Why.** Executing 'continue' immediately jumps to the next loop iteration,
bypassing all subsequent statements in the loop body. When buffer pointers or
stride increments are placed at the bottom, an early 'continue' leaves pointers
at stale offsets, causing subsequent iterations to overwrite the same memory or
corrupt downstream calculations.

## Examples

Bad:

```cpp
// Bad: `continue` skips the pitch advancement at the bottom of the loop.
for (int row = 0; row < height; ++row) {
  uint8_t* dest_scan = dest_buf;
  if (bpp == 4) {
    ProcessRgbaRow(dest_scan, width);
    continue;
  }
  ProcessRgbRow(dest_scan, width);
  dest_buf += dest_pitch;
}
```

Good:

```cpp
// Good: Use if-else so `dest_buf` advances on every iteration.
for (int row = 0; row < height; ++row) {
  uint8_t* dest_scan = dest_buf;
  if (bpp == 4) {
    ProcessRgbaRow(dest_scan, width);
  } else {
    ProcessRgbRow(dest_scan, width);
  }
  dest_buf += dest_pitch;
}
```
