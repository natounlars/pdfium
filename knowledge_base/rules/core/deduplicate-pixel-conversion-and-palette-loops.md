---
name: pdfium/core/deduplicate-pixel-conversion-and-palette-loops
description: When converting bitmap buffers or mapping palettes across multiple bit-depth branches, extract repeated row iteration loops and bounds checks into shared helper functions
rubric: design
severity: should_fix
---

**Rule.** When performing bitmap buffer transformations or palette index lookups
across multiple format or bit-depth branches (such as 1bpp and 8bpp
conversions), extract the repeated row-by-row iteration, stride offsets, and
bounds-checking logic into a shared helper function. Do not duplicate identical
pixel conversion loops in separate conditional branches.

**Why.** Duplicating pixel transformation loops across multiple format branches
bloats rendering code and increases the risk of subtle inconsistencies in row
stride calculations, buffer bounds checks, and color format conversions during
future maintenance.

## Examples

Bad:

```cpp
// In 1bpp branch:
dst32_storage = DataVector<uint32_t>(Fx2DSizeOrDie(width, height));
pdfium::span<SkPMColor> dst32_pixels(dst32_storage);
for (int y = 0; y < height; ++y) {
  const uint8_t* src_row = static_cast<const uint8_t*>(buffer) + y * row_bytes;
  pdfium::span<uint32_t> dst_row = dst32_pixels.subspan(y * width);
  for (int x = 0; x < width; ++x) {
    unsigned index = src_row[x];
    if (index >= kMaxPaletteSize)
      index = 0;
    dst_row[x] = new_palette[index];
  }
}
// Duplicate loop repeated in 8bpp branch...
```

Good:

```cpp
void Fill32BppDestStorageWithPalette(pdfium::span<const uint32_t> palette,
                                     size_t palette_size,
                                     int width,
                                     int height,
                                     bool rgb_byte_order,
                                     DataVector<uint32_t>& dst32_storage,
                                     void** buffer,
                                     int* row_bytes,
                                     SkColorType* color_type) {
  dst32_storage = DataVector<uint32_t>(Fx2DSizeOrDie(width, height));
  pdfium::span<SkPMColor> dst32_pixels(dst32_storage);
  for (int y = 0; y < height; ++y) {
    const uint8_t* src_row =
        static_cast<const uint8_t*>(*buffer) + y * (*row_bytes);
    pdfium::span<uint32_t> dst_row = dst32_pixels.subspan(y * width);
    for (int x = 0; x < width; ++x) {
      unsigned index = src_row[x];
      if (index >= palette_size)
        index = 0;
      dst_row[x] = palette[index];
    }
  }
  *buffer = dst32_storage.data();
  *row_bytes = width * sizeof(uint32_t);
  *color_type = Get32BitSkColorType(rgb_byte_order);
}
```
