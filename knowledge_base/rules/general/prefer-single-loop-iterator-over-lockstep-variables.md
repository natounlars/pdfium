---
name: pdfium/prefer-single-loop-iterator-over-lockstep-variables
description: When writing for loops, use a single iterator variable and compute derived indices as offsets in the loop body instead of advancing lock-step counters
rubric: readability
severity: nit
---

**Rule.** Prefer using a single loop iterator variable and computing derived
indices or offsets within the loop body instead of declaring and incrementing
multiple lock-step counters in the loop header.

**Why.** Maintaining multiple loop variables that advance in lock-step clutters
the loop header and adds redundant mutable state when secondary positions are
simple constant offsets of the primary iterator variable.

## Examples

Bad:

```cpp
for (int32_t input_x = 0, output_x = left_padding; input_x < old_length;
     ++input_x, ++output_x) {
  output[output_x] = input[input_x];
}
```

Good:

```cpp
for (int32_t input_x = 0; input_x < old_length; ++input_x) {
  int32_t output_x = input_x + left_padding;
  output[output_x] = input[input_x];
}
```
