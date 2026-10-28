---
name: pdfium/core/use-format-helpers-for-bitmap-components
description: When calculating bitmap component counts, strides, or buffer byte sizes, use GetCompsFromFormat(), GetBppFromFormat(), or sizeof(FX_ARGB) instead of magic numbers
rubric: readability
severity: nit
---

**Rule.** When calculating bitmap component counts, bytes per pixel, scanline
strides, or buffer byte sizes, derive values using `GetCompsFromFormat()`,
`GetBppFromFormat()`, or `sizeof(FX_ARGB)` rather than hardcoding magic numbers
(such as `3` or `4`). Query the format from the bitmap (e.g., `GetFormat()`) to
ensure calculations remain robust against format changes.

**Why.** Hardcoding magic numbers for color components or bytes per pixel
obscures intent and can introduce silent buffer calculation bugs if the
underlying bitmap format changes. Deriving sizes from the `FXDIB_Format` or
struct definitions keeps memory sizing explicitly coupled to the format.

## Examples

Bad:

```cpp
// Hardcoding 4 for bytes per pixel / component count
const size_t byte_size = Fx2DSizeOrDie(m_SrcWidth, 4);
```

Good:

```cpp
// Deriving component count directly from the bitmap's format
const size_t byte_size = Fx2DSizeOrDie(
    m_SrcWidth, GetCompsFromFormat(m_pDeviceBitmap->GetFormat()));
```
