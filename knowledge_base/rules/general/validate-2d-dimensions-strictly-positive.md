---
name: pdfium/validate-2d-dimensions-strictly-positive
description: When validating 2D sizes or dimensions, verify both dimensions are strictly positive using width <= 0 || height <= 0 rather than checking width == 0 && height == 0
rubric: correctness
severity: should_fix
---

**Rule.** When validating 2D sizes, pixel bounds, or image/mask dimensions (such
as CFX_Size, CFX_SizeF, or explicit width/height parameters), check that both
dimensions are strictly positive using `width <= 0 || height <= 0` (or `width >
0 && height > 0`). Do not check `width == 0 && height == 0` or split zero and
negative checks in a way that allows degenerate dimensions where only one
dimension is zero (such as 100x0 or 0x200) to pass validation.

**Why.** A 2D size or dimension where either width or height is non-positive
represents an empty or invalid image or rectangle. Checking `width == 0 &&
height == 0` falsely treats degenerate dimensions with one zero dimension as
valid non-empty inputs, which can cause division by zero, invalid buffer
allocations, or rendering errors.

## Examples

Bad:

```cpp
// Flawed: allows degenerate 100x0 or 0x200 dimensions through.
if (mask_size.width == 0 && mask_size.height == 0) {
  return false;
}
if (mask_size.width < 0 || mask_size.height < 0) {
  return false;
}
```

Good:

```cpp
// Correct: rejects any non-positive dimension.
if (mask_size.width <= 0 || mask_size.height <= 0) {
  return false;
}
```
