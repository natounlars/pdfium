---
name: pdfium/return-false-on-invalid-safe-offset-in-validation-loops
description: When validating buffers, image dimensions, or offsets in a loop, return false on arithmetic overflow or invalid offset rather than breaking out
rubric: correctness
severity: should_fix
---

**Rule.** In input, buffer, or image validation loops that verify data integrity
and return a boolean success status, return false immediately when an offset or
calculation is invalid (such as !safe_offset.IsValid()). Do not use break to
exit the loop on error, which causes execution to fall through to return true
and allows invalid or out-of-bounds input to pass validation.

**Why.** Breaking out of a validation loop on arithmetic overflow or
out-of-bounds offset terminates iteration prematurely and falls through to the
end of the function, falsely reporting success (return true). This allows
malformed data or integer overflows to bypass validation, leading to
out-of-bounds memory accesses or crashes in subsequent processing.

## Examples

Bad:

```cpp
bool ValidateScanlines(int height, size_t row_stride) {
  FX_SAFE_SIZE_T safe_row_off = 0;
  for (int y = 0; y < height; ++y, safe_row_off += row_stride) {
    if (!safe_row_off.IsValid()) {
      break;  // BUG: Exits loop early and returns true.
    }
    // Validate row at safe_row_off.ValueOrDie()...
  }
  return true;
}
```

Good:

```cpp
bool ValidateScanlines(int height, size_t row_stride) {
  FX_SAFE_SIZE_T safe_row_off = 0;
  for (int y = 0; y < height; ++y, safe_row_off += row_stride) {
    if (!safe_row_off.IsValid()) {
      return false;
    }
    // Validate row at safe_row_off.ValueOrDie()...
  }
  return true;
}
```
