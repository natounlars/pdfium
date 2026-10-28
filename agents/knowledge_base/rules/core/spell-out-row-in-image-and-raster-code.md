---
name: pdfium/core/spell-out-row-in-image-and-raster-code
description: In image decoding, rasterization, and pixel-processing code, spell out `row` in identifiers instead of abbreviating as `r` to avoid ambiguity with red color channels
rubric: readability
severity: should_fix
---

**Rule.** In image decoding, rasterization, and graphics pixel-processing code,
spell out `row` (e.g., `start_row`, `end_row`, `src_row`, `dst_row`, `curr_row`)
instead of abbreviating it as `r` or `_r`. Reserve `r` / `_r` strictly for red
color channels in RGB/RGBA formats or geometric radii.

**Why.** In image codecs and raster graphics code, `r` standardly represents the
red color channel or geometric radius. Abbreviating scanline row indices or
counts as `r` causes confusion with color channel components, pixel sample
values, or radius parameters.

## Examples

Bad:

```cpp
int start_r = top_down_ ? rows_forwarded_ : (height - rows_decoded);
int end_r = top_down_ ? rows_decoded : (height - rows_forwarded_);
for (int r = start_r; r < end_r; ++r) {
  ProcessScanline(r);
}
```

Good:

```cpp
int start_row = top_down_ ? rows_forwarded_ : (height - rows_decoded);
int end_row = top_down_ ? rows_decoded : (height - rows_forwarded_);
for (int row = start_row; row < end_row; ++row) {
  ProcessScanline(row);
}
```
