---
name: pdfium/core/bulk-scanline-updates-for-bitmap-rectangles
description: When filling or modifying rectangular regions in a bitmap, bulk-initialize background pixels with Clear() and update bounded scanlines in bulk
rubric: safety
severity: should_fix
---

**Rule.** When filling, masking, or modifying a rectangular region within a
bitmap or image buffer, bulk-initialize background pixels with
CFX_DIBitmap::Clear() (or Clear()) if necessary, bound row iteration to the
rectangle's vertical bounds ([rect.top, rect.bottom)), and update each row's
scanline segment in bulk (using span slicing, std::ranges::fill, spancpy, or
memset). Avoid iterating over all image pixels with full-dimension loops and
per-pixel bounding-box coordinate checks.

**Why.** Iterating over every pixel of the full bitmap with per-pixel rectangle
containment checks in the inner loop introduces branch overhead and cache
inefficiency. Initializing background values upfront with Clear() and updating
bounded scanline segments in bulk avoids redundant pixel evaluation and
leverages optimized vectorized memory operations.

## Examples

Bad:

```cpp
for (int row = 0; row < bitmap->GetHeight(); ++row) {
  uint8_t* dest = bitmap->GetWritableScanline(row).data();
  for (int col = 0; col < bitmap->GetWidth(); ++col) {
    if (row >= rect.top && row < rect.bottom && col >= rect.left &&
        col < rect.right) {
      dest[col] = alpha;
    } else {
      dest[col] = 0xff;
    }
  }
}
```

Good:

```cpp
bitmap->Clear(0xff000000);
for (int row = rect.top; row < rect.bottom; ++row) {
  auto scanline = bitmap->GetWritableScanline(row).subspan(rect.left,
                                                           rect.Width());
  std::ranges::fill(scanline, alpha);
}
```
