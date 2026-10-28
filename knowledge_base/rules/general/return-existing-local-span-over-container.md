---
name: pdfium/return-existing-local-span-over-container
description: When returning a span from a function where a local span is already constructed, return that local span instead of the backing container
rubric: readability
severity: should_fix
---

**Rule.** When a function returns a `pdfium::span` and has already constructed
and manipulated a local span variable wrapping a container or buffer, return
that local span variable directly rather than returning the underlying
container. Reusing the existing local span makes the returned view explicit and
avoids redundant span re-creations.

**Why.** Returning the existing local span variable makes it clear that the
function returns the exact buffer view just operated on, improves readability,
and avoids redundant implicit span conversions from the backing container.

## Examples

Bad:

```cpp
pdfium::span<uint8_t> ProgressiveDecoder::PngAskScanlineBuf(int line) {
  ...
  pdfium::span<uint8_t> dest_span = pdfium::span(decode_buf_);
  fxcrt::Copy(src_span.first(byte_size), dest_span);
  return decode_buf_;
}
```

Good:

```cpp
pdfium::span<uint8_t> ProgressiveDecoder::PngAskScanlineBuf(int line) {
  ...
  pdfium::span<uint8_t> dest_span = pdfium::span(decode_buf_);
  fxcrt::Copy(src_span.first(byte_size), dest_span);
  return dest_span;
}
```
