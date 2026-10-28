---
name: pdfium/advance-spans-incrementally-in-loops
description: When sequentially reading or writing fixed-size chunks of a span across loop iterations, advance the span incrementally with .subspan() instead of computing strided index arithmetic
rubric: readability
severity: nit
---

**Rule.** When sequentially reading or writing fixed-size chunks of a buffer
wrapped in a `pdfium::span` (or `base::span`) across loop iterations, consume or
write elements from the front (such as with `.first<N>()` or constant low
indices `span[0], span[1], ...`) and advance the span incrementally with `span =
span.subspan(N)` (or `.subspan<N>()`). Avoid computing manual offset expressions
such as `.subspan(N * i)` or strided index arithmetic (`i * N + offset`).

**Why.** Incrementally advancing the span keeps element access indices small and
constant, eliminates manual multiplication and strided offset arithmetic across
loop iterations, prevents indexing calculation errors, and keeps buffer
consumption idiomatic and consistent.

## Examples

Bad:

```cpp
// Bad: Computing strided offset expressions and index multipliers across iterations
for (size_t i = 0; i < 4; ++i) {
  x[i] = ct[i] = fxcrt::GetUInt32MSBFirst(src.subspan(4 * i).first<4u>());
}
src = src.subspan<16u>();

for (size_t i = 0; i < palette_size; ++i) {
  uint32_t argb = pBitmap->GetPaletteArgb(i);
  size_t idx = i * 3;
  color_table[idx] = FXARGB_R(argb);
  color_table[idx + 1] = FXARGB_G(argb);
  color_table[idx + 2] = FXARGB_B(argb);
}
```

Good:

```cpp
// Good: Incrementally advance span and access chunk elements from the front
for (size_t i = 0; i < 4; ++i) {
  x[i] = ct[i] = fxcrt::GetUInt32MSBFirst(src.first<4u>());
  src = src.subspan<4u>();
}

for (size_t i = 0; i < palette_size; ++i) {
  uint32_t argb = pBitmap->GetPaletteArgb(i);
  color_table[0] = FXARGB_R(argb);
  color_table[1] = FXARGB_G(argb);
  color_table[2] = FXARGB_B(argb);
  color_table = color_table.subspan(3);
}
```
