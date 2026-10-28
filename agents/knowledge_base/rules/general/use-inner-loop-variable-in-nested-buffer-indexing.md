---
name: pdfium/use-inner-loop-variable-in-nested-buffer-indexing
description: When indexing into multi-channel or multi-dimensional buffers within nested loops, verify that inner offset calculations use the inner loop iteration variable rather than an outer variable
rubric: correctness
severity: blocking
---

**Rule.** When indexing into multi-channel, multi-component, or
multi-dimensional spans or buffers within nested loops, ensure offset and index
calculations in the inner loop body use the inner loop's iteration variable
(such as a channel or column index) rather than repeating the outer loop's
iteration variable.

**Why.** Using an outer loop induction variable inside an inner loop over
channels, components, or dimensions causes the loop to repeatedly read and
overwrite the same buffer offset during each inner iteration while leaving other
channel offsets unpopulated, introducing silent data corruption or rendering
glitches.

## Examples

Bad:

```cpp
for (int i = 0; i < pixels; ++i) {
  // Bug: inner loop over channels 'c' mistakenly indexes with outer variable 'i'
  for (uint32_t c = 0; c < 3; ++c) {
    dest_span[dest_span_idx + i] = cache_[index + i];
  }
  dest_span_idx += 3;
}
```

Good:

```cpp
for (int i = 0; i < pixels; ++i) {
  // Correct: inner loop indexes channel offsets with inner variable 'c'
  for (uint32_t c = 0; c < 3; ++c) {
    dest_span[dest_span_idx + c] = cache_[index + c];
  }
  dest_span_idx += 3;
}
```
