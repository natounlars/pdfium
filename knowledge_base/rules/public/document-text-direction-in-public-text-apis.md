---
name: pdfium/public/document-text-direction-in-public-text-apis
description: When documenting public text and font C APIs (public/*.h), specify that 1D character positions, glyph widths, and advances apply horizontally or vertically based on writing direction
rubric: readability
severity: should_fix
---

**Rule.** In public C API header documentation comments (`public/*.h`), when
describing one-dimensional character positions, glyph widths, relative advances,
spacing offsets, or displacements in text and font APIs (e.g., `FPDFText_*`,
`FPDFFont_*`), explicitly specify that values apply along the writing axis
(either horizontally or vertically depending on the text object's or font's
writing direction). Do not describe 1D coordinates or displacements as purely
horizontal, since PDF supports vertical writing modes (such as vertical CID
fonts).

**Why.** PDF text objects and CID fonts support both horizontal and vertical
writing modes. Describing 1D character positions, relative advances, offsets, or
glyph metrics as strictly horizontal leaves vertical text behavior unspecified
and misleads embedders into assuming vertical text is unsupported or that
coordinates always represent X-axis offsets.

## Examples

Bad:

```cpp
// Example 1: Describing relative advances as strictly horizontal
// positions    - pointer to an array of relative horizontal advances to be set.
// count        - number of elements in |positions|.
//
// The |positions| array specifies the relative horizontal advance in points
// for each character.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFText_SetPositions(FPDF_PAGEOBJECT text_object,
                      const float* positions,
                      size_t count);

// Example 2: Describing 1D character positions as horizontal
// The |positions| array specifies the horizontal position in points for each
// character except the first one.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFText_SetPositions(FPDF_PAGEOBJECT text_object,
                      const float* positions,
                      size_t count);
```

Good:

```cpp
// Example 1: Specifying relative advances apply horizontally or vertically
// positions    - pointer to an array of relative advances to be set.
// count        - number of elements in |positions|.
//
// The |positions| array specifies the relative advances in points for each
// character. The direction is either horizontal or vertical, depending on the
// direction of text in |text_object|.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFText_SetPositions(FPDF_PAGEOBJECT text_object,
                      const float* positions,
                      size_t count);

// Example 2: Clarifying origin, implied values, and horizontal/vertical direction
// The |positions| array specifies the position in points for each character
// except the first one. The first character has an implied position value of 0.
// All positions are relative to the origin of the text object. The direction is
// either horizontal or vertical, depending on the direction of text in
// |text_object|.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFText_SetPositions(FPDF_PAGEOBJECT text_object,
                      const float* positions,
                      size_t count);
```
