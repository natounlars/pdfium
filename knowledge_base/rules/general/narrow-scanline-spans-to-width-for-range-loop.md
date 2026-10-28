---
name: pdfium/narrow-scanline-spans-to-width-for-range-loop
description: When iterating over bitmap scanlines or row buffers, constrain the span to the active width using .first(width) and prefer range-based for loops over raw indexing
rubric: safety
severity: should_fix
---

**Rule.** When iterating over bitmap scanlines or padded row buffers obtained
via GetScanline(), GetWritableScanline(), or GetWritableScanlineAs<T>(),
restrict the span to the active element count using .first(width) or subspan(0,
width). Iterate over pixel elements using range-based for loops rather than
indexing by column offset into the unconstrained row buffer.

**Why.** Scanline accessors return spans sized to the full row stride or pitch,
which frequently contains trailing alignment padding bytes beyond valid pixel
data. Restricting the span to the active bitmap width prevents out-of-bounds
reads and writes into uninitialized padding memory. Using range-based for loops
eliminates manual index arithmetic and off-by-one bounds errors.

## Examples

Bad:

```cpp
// Bad: Indexing into an unconstrained scanline buffer sized to the full row stride.
auto dib_buf =
    pBitmap->GetWritableScanlineAs<uint32_t>(row);
for (int column = 0; column < width; ++column) {
  dib_buf[column] = shading_steps[index];
}
```

Good:

```cpp
// Good: Restricting span to width with .first(width) and iterating via range-based for loop.
auto dest_buf =
    pBitmap->GetWritableScanlineAs<uint32_t>(row).first(width);
size_t column_counter = 0;
for (auto& pix : dest_buf) {
  const float column = static_cast<float>(column_counter++);
  pix = shading_steps[index];
}
```
