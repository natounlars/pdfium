---
name: pdfium/core/match-pixel-channel-byte-offsets-to-format-layout
description: When serializing or deserializing 32-bit ARGB colors to or from pixel byte buffers, map channel byte offsets to the target format layout instead of ARGB integer order
rubric: correctness
severity: should_fix
---

**Rule.** When writing or refactoring pixel buffer serialization and
deserialization helpers (such as FXARGB_SetDIB(), FXARGB_GetDIB(), or
FXARGB_SetRGBOrderDIB()), ensure color channels are mapped to byte offsets
matching the target pixel format's physical memory layout. For standard DIB
formats (BGRA), map bytes 0, 1, 2, 3 to Blue, Green, Red, Alpha; for RGB-order
DIB formats (RGBA), map bytes 0, 1, 2, 3 to Red, Green, Blue, Alpha. Do not
confuse 32-bit FX_ARGB integer bit layout (0xAARRGGBB) with memory byte order by
placing alpha at byte offset 0.

**Why.** In 32-bit integer FX_ARGB values, the alpha channel occupies the high
byte (0xAARRGGBB), whereas in both BGRA (standard DIB) and RGBA (RGB-order DIB)
pixel byte buffers, the alpha channel is stored at byte offset 3. Placing alpha
at byte offset 0 corrupts all color components and shifts channel data across
the destination pixel buffer.

## Examples

Bad:

```cpp
inline void FXARGB_SetRGBOrderDIB(pdfium::span<uint8_t, 4> p, uint32_t argb) {
  // Bug: Maps 32-bit ARGB integer bit order directly to byte offsets 0..3.
  p[0] = FXARGB_A(argb);
  p[1] = FXARGB_R(argb);
  p[2] = FXARGB_G(argb);
  p[3] = FXARGB_B(argb);
}
```

Good:

```cpp
inline void FXARGB_SetRGBOrderDIB(pdfium::span<uint8_t, 4> p, uint32_t argb) {
  // Correct: RGB-order DIB format places R, G, B, A at byte offsets 0..3.
  p[0] = FXARGB_R(argb);
  p[1] = FXARGB_G(argb);
  p[2] = FXARGB_B(argb);
  p[3] = FXARGB_A(argb);
}
```
