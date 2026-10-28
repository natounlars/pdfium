---
name: pdfium/core/use-pixel-structs-with-reinterpret-span
description: When processing multi-component pixel scanlines or buffers, use fxcrt::reinterpret_span with typed pixel structs like FX_BGRA_STRUCT and fxcrt::Zip() instead of manual byte offsets
rubric: readability
severity: should_fix
---

**Rule.** When reading, writing, or converting multi-component pixel scanlines
or image buffers (such as BGRA, RGBA, RGB, or BGR), convert byte spans using
fxcrt::reinterpret_span or GetWritableScanlineAs with typed pixel structs (e.g.,
FX_BGRA_STRUCT<uint8_t>, FX_BGR_STRUCT<uint8_t>, FX_RGBA_STRUCT<uint8_t>,
FX_RGB_STRUCT<uint8_t>) and access channels via named members (.red, .green,
.blue, .alpha). Avoid manual byte index arithmetic and multiplier offsets (such
as col * 3 or col * 4 + offset). When converting between paired spans, iterate
with fxcrt::Zip() and copy the source struct into a local variable inside the
loop body before assigning to destination fields to prevent aliasing.

**Why.** Reinterpreting raw byte spans into strongly typed pixel structures
replaces error-prone magic-offset arithmetic (e.g., col * 4 + 1) with direct,
self-documenting member access (dest.green), preventing off-by-one or
swapped-channel bugs and enforcing channel layout at compile time. Pairing typed
spans with fxcrt::Zip() eliminates manual induction variable management and
optimizes loop bounds checks. Copying source struct elements to a local variable
prevents compiler aliasing hazards between source and destination spans.

## Examples

Bad:

```cpp
// Bad: Manual byte offset calculations and multiplier arithmetic.
pdfium::span<uint8_t> dest_span(mask_buf_);
for (size_t col = 0; col < width; ++col) {
  const size_t dest_index = col * 4;
  dest_span[dest_index] = FXARGB_B(palette[index]);
  dest_span[dest_index + 1] = FXARGB_G(palette[index]);
  dest_span[dest_index + 2] = FXARGB_R(palette[index]);
  dest_span[dest_index + 3] = alpha;
}

// Bad: Manual multi-channel indexing between separate buffers.
for (size_t col = 0; col < width; ++col) {
  dest_span[col * 4] = src_span[col * 3];
  dest_span[col * 4 + 1] = src_span[col * 3 + 1];
  dest_span[col * 4 + 2] = src_span[col * 3 + 2];
}
```

Good:

```cpp
// Good: Reinterpreting to FX_BGRA_STRUCT and accessing named members.
auto dest_span = fxcrt::reinterpret_span<FX_BGRA_STRUCT<uint8_t>>(
                     pdfium::span(mask_buf_))
                     .first(width);
for (auto [src, dest] : fxcrt::Zip(src_span, dest_span)) {
  dest.blue = FXARGB_B(palette[src]);
  dest.green = FXARGB_G(palette[src]);
  dest.red = FXARGB_R(palette[src]);
  dest.alpha = alpha;
}

// Good: Pairing typed spans with fxcrt::Zip and using local copy for aliasing safety.
auto src_span =
    fxcrt::reinterpret_span<const FX_BGR_STRUCT<uint8_t>>(src_line).first(width);
for (auto [src, dest] : fxcrt::Zip(src_span, dest_span)) {
  const FX_BGR_STRUCT<uint8_t> bgr = src;
  dest.blue = bgr.blue;
  dest.green = bgr.green;
  dest.red = bgr.red;
}
```
