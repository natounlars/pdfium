---
name: pdfium/validate-coordinate-additions-against-integer-overflow
description: When computing rectangular bounds or coordinate extents from caller-supplied inputs, validate additions against integer overflow using FX_SAFE_INT32 or CheckedNumeric
rubric: correctness
severity: should_fix
---

**Rule.** When calculating rectangular bounds or coordinate extents (such as
right or bottom edges from left + width or top + height) from caller-supplied
arguments or untrusted input, do not use unchecked integer addition. Use checked
arithmetic types (such as FX_SAFE_INT32, FX_SAFE_UINT32, or
pdfium::CheckedNumeric) to validate against integer overflow before constructing
rect objects or passing values to rendering routines.

**Why.** Caller-supplied dimensions and coordinates from public APIs or
malformed PDF streams can overflow 32-bit signed integers, causing undefined
behavior and corrupted rect boundaries. Using checked arithmetic ensures
coordinate overflow is detected and rejected gracefully before rendering or
clipping.

## Examples

Bad:

```cpp
// Bad: Unchecked integer additions can overflow if left + width exceeds INT_MAX.
FX_RECT fill_rect(left, top, left + width, top + height);
RenderRect(fill_rect);
```

Good:

```cpp
// Good: Validate coordinate additions using checked arithmetic types.
FX_SAFE_INT32 right = left;
right += width;
FX_SAFE_INT32 bottom = top;
bottom += height;
if (!right.IsValid() || !bottom.IsValid()) {
  return false;
}
FX_RECT fill_rect(left, top, right.ValueOrDie(), bottom.ValueOrDie());
RenderRect(fill_rect);
```
