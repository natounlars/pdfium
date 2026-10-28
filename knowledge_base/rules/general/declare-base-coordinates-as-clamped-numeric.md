---
name: pdfium/declare-base-coordinates-as-clamped-numeric
description: When computing derived bounds or offsets with ClampedNumeric or CheckedNumeric, declare base values as safe numeric types for inline expressions
rubric: readability
severity: nit
---

**Rule.** When computing derived coordinates, bounds, or offsets (such as right
= left + width or bottom = top - height) using ClampedNumeric or CheckedNumeric,
declare base values as ClampedNumeric or CheckedNumeric. This enables computing
derived values cleanly inline within expressions via arithmetic operator
overloading rather than creating mutable intermediate variables with += or -=
statements.

**Why.** Declaring base operands as ClampedNumeric or CheckedNumeric propagates
safe numeric types across binary arithmetic operations with native scalars,
eliminating verbose temporary variables, mutable state, and repetitive
accumulator assignments.

## Examples

Bad:

```cpp
FT_Pos left = FXFT_Get_Glyph_HoriBearingX(face);
FT_Pos top = FXFT_Get_Glyph_HoriBearingY(face);

pdfium::ClampedNumeric<FT_Pos> right = left;
right += FXFT_Get_Glyph_Width(face);
pdfium::ClampedNumeric<FT_Pos> bottom = top;
bottom -= FXFT_Get_Glyph_Height(face);

return FX_RECT(TT2PDF(left, face), TT2PDF(top, face), TT2PDF(right, face),
               TT2PDF(bottom, face));
```

Good:

```cpp
pdfium::ClampedNumeric<FT_Pos> left = FXFT_Get_Glyph_HoriBearingX(face);
pdfium::ClampedNumeric<FT_Pos> top = FXFT_Get_Glyph_HoriBearingY(face);
return FX_RECT(TT2PDF(left, face), TT2PDF(top, face),
               TT2PDF(left + FXFT_Get_Glyph_Width(face), face),
               TT2PDF(top - FXFT_Get_Glyph_Height(face), face));
```
