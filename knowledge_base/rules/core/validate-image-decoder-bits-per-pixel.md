---
name: pdfium/core/validate-image-decoder-bits-per-pixel
description: When parsing image format headers from untrusted input in image decoders, validate bits-per-pixel and bit-depth fields and reject unsupported values early
rubric: safety
severity: should_fix
---

**Rule.** When parsing image format headers or metadata from untrusted input in
image decoders, validate that header fields such as bits-per-pixel (bpp), bit
depth, or color format contain supported values. Reject unsupported or invalid
values early via standard control flow (such as returning an error status or
std::nullopt) rather than assuming fallback configurations.

**Why.** Image data from untrusted sources can specify arbitrary or malformed
bit depths and format tags. Unchecked values can lead to unexpected decoder
states, incorrect palette or channel indexing, integer overflows during pitch
and buffer size calculations, or out-of-bounds memory accesses during scanline
decoding.

## Examples

Bad:

```cpp
// Parsing BMP header without validating supported bit depths.
uint32_t bpp = fxcrt::GetUInt16LSBFirst(span.subspan<28, 2>());
bpp_ = bpp;
components_ = (bpp == 32) ? 4 : 3;
```

Good:

```cpp
// Explicitly validate supported bit depths and reject unknown formats early.
uint32_t bpp = fxcrt::GetUInt16LSBFirst(span.subspan<28, 2>());
switch (bpp) {
  case 1:
  case 4:
  case 8:
  case 16:
  case 24:
  case 32:
    bpp_ = bpp;
    components_ = (bpp == 32) ? 4 : 3;
    break;
  default:
    return Decoder::Status::kFail;
}
```
