---
name: pdfium/core/core-prefer-variation-over-mm-in-font-names
description: When declaring font manipulation methods or FreeType wrappers for variable fonts, use modern 'Variation' terminology instead of legacy 'MM' abbreviations
rubric: readability
severity: nit
---

**Rule.** Use modern domain terminology (such as `Variation`, `VariationAxis`,
or `VariationDescriptor`) rather than legacy `MM` (Multiple Master)
abbreviations when naming font manipulation methods, member variables, and
FreeType wrappers. While underlying C libraries like FreeType use `MM` in
functions such as `FT_Get_MM_Var` and `FT_Set_MM_Design_Coordinates`, PDFium's
C++ abstractions should use `Variation`.

**Why.** Multiple Master is an obsolete legacy format name, whereas font
variations / variable fonts is the standard modern terminology. Using
`Variation` in PDFium abstractions keeps internal APIs clean, consistent, and
decoupled from legacy C library nomenclature.

## Examples

Bad:

```cpp
// Inside CFX_Face:
void AdjustMMParams(int glyph_index, int dest_width, int weight);
```

Good:

```cpp
// Inside CFX_Face:
void AdjustVariationParams(int glyph_index, int dest_width, int weight);
```
