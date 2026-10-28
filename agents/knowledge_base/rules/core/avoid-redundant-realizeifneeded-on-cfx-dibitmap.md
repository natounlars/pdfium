---
name: pdfium/core/avoid-redundant-realizeifneeded-on-cfx-dibitmap
description: When processing bitmaps returned by CFX_DIBBase transformation methods like FlipImage, StretchTo, or ClipTo, do not call RealizeIfNeeded because they already return CFX_DIBitmap
rubric: readability
severity: nit
---

**Rule.** Do not call RealizeIfNeeded() on the return values of CFX_DIBBase
methods that return a concrete CFX_DIBitmap (such as FlipImage(), StretchTo(),
ClipTo(), ConvertTo(), TransformTo(), or SwapXY()). Store their return value
directly as RetainPtr<CFX_DIBitmap> or RetainPtr<const CFX_DIBitmap> rather than
invoking RealizeIfNeeded().

**Why.** RealizeIfNeeded() ensures an abstract CFX_DIBBase has a contiguous
backing buffer before passing it to drivers (such as Win32 GDI) that require
contiguous scanlines. Image transformation and crop methods on CFX_DIBBase
already allocate and return a concrete CFX_DIBitmap with contiguous backing
memory, making subsequent RealizeIfNeeded() calls redundant.

## Examples

Bad:

```cpp
RetainPtr<CFX_DIBBase> flipped_source = source->FlipImage(false, true);
if (!flipped_source) {
  return false;
}
RetainPtr<const CFX_DIBitmap> realized_source =
    flipped_source->RealizeIfNeeded();
```

Good:

```cpp
RetainPtr<CFX_DIBitmap> flipped_source = source->FlipImage(false, true);
if (!flipped_source) {
  return false;
}
// `flipped_source` is already a concrete CFX_DIBitmap with a contiguous buffer.
```
