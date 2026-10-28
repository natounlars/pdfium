---
name: pdfium/core/no-in-place-format-mutation-of-caller-bitmaps
description: When adapting caller bitmaps or transferring pixel data, do not mutate inputs in place or create redundant intermediate copies before TransferBitmap
rubric: safety
severity: should_fix
---

**Rule.** Do not convert the format or buffer layout of a caller-provided bitmap
in place to satisfy rendering driver requirements; render to a temporary bitmap
and transfer pixels back upon completion. When transferring between bitmaps of
differing formats via CFX_DIBitmap::TransferBitmap(), pass the source bitmap
directly without creating an intermediate copy or calling ConvertFormat(), as
TransferBitmap() handles format conversions directly into the destination
without modifying the source.

**Why.** Mutating a caller's bitmap format in place violates external API
contracts and corrupts embedder state. Creating an explicit copy and calling
ConvertFormat() before TransferBitmap() causes redundant memory allocations and
buffer copies, because TransferBitmap() accepts a const source and converts
pixel formats directly into the destination buffer.

## Examples

Bad:

```cpp
// Anti-pattern 1: Mutating caller's bitmap in place during driver init.
if (pBitmap->GetFormat() == FXDIB_Format::kBgr) {
  pBitmap->ConvertFormat(FXDIB_Format::kArgb);
  bitmap_ = std::move(pBitmap);
}

// Anti-pattern 2: Redundant copy and format conversion before TransferBitmap.
auto copy = pdfium::MakeRetain<CFX_DIBitmap>();
if (copy->Copy(bitmap_) && copy->ConvertFormat(FXDIB_Format::kBgr)) {
  original_bitmap_->TransferBitmap(width, height, copy, 0, 0);
}
```

Good:

```cpp
// Driver init: render to a temporary bitmap if format adaptation is needed.
if (pBitmap->GetFormat() == FXDIB_Format::kBgr) {
  original_bitmap_ = std::move(pBitmap);
  bitmap_ = pdfium::MakeRetain<CFX_DIBitmap>();
  bitmap_->Create(width, height, FXDIB_Format::kArgb);
  bitmap_->TransferBitmap(width, height, original_bitmap_, 0, 0);
}

// Driver flush/dtor: transfer directly without intermediate copy or ConvertFormat.
if (original_bitmap_) {
  original_bitmap_->TransferBitmap(width, height, bitmap_, 0, 0);
}
```
