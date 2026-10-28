---
name: pdfium/core/scale-channel-directly-by-float-alpha
description: When scaling 8-bit channels or clip masks by a normalized float alpha, multiply directly by the float alpha instead of round-tripping through integer division by 255
rubric: safety
severity: should_fix
---

**Rule.** When scaling 8-bit color channels, clip masks, or coverage values by a
normalized floating-point alpha (in the range [0.0, 1.0]), multiply the channel
value directly by the float alpha. Do not convert the float alpha to an integer
in [0, 255] only to perform integer multiplication and division by 255 in
scanline loops.

**Why.** Round-tripping a normalized float alpha into an 8-bit integer
introduces redundant multiplication and division operations inside hot scanline
loops, while also introducing quantization error from intermediate integer
rounding and division truncation.

## Examples

Bad:

```cpp
const int bitmap_alpha = FXSYS_roundf(m_Alpha * 255);
for (int i = 0; i < dest_width; ++i) {
  add_clip_scan[i] = clip_scan[i] * bitmap_alpha / 255;
}
```

Good:

```cpp
for (int i = 0; i < dest_width; ++i) {
  add_clip_scan[i] = clip_scan[i] * m_Alpha;
}
```
