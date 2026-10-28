---
name: pdfium/document-non-obvious-calculations
description: When implementing non-obvious calculations, scaling ratios, coordinate transformations, or specification-mandated compensation logic, add explanatory comments clarifying intent, units, and rationale.
rubric: readability
severity: should_fix
---

**Rule.** Precede non-obvious mathematical formulas, coordinate transformations,
scaling ratios, dimension adjustments, or specification-mandated compensation
logic with an explanatory code comment. Describe what the calculation achieves
and clarify the relationship between source and target units, coordinate spaces,
or bounding quantities. Additionally, when implementing counter-intuitive
adjustments (such as applying rotation or translation matrices when handling
kNoRotate or fixed-position flags, or inverting coordinates to compensate for
page rotation or view scaling), explicitly document why the adjustment is
required by specification or geometry.

**Why.** Mathematical adjustments, unit conversions, scaling ratios, and
counter-intuitive geometric compensations are rarely self-describing from
arithmetic or matrix operations alone. Clear explanatory comments help reviewers
and future maintainers verify the correctness of formulas and understand
domain-specific or spec-mandated adjustments without reverse-engineering the
math.

## Examples

Bad:

```cpp
// Variant 1: Unexplained scaling or dimension ratio calculation.
if (pdf_glyph_width > 0 && font_glyph_width > 0) {
  font.setScaleX(scaleX * SkIntToScalar(pdf_glyph_width) / font_glyph_width);
}

// Variant 2: Unexplained compensation logic for kNoRotate.
if ((annot->GetFlags() & pdfium::annotation_flags::kNoRotate) &&
    page->GetPageRotation() != 0) {
  const float offset_x = annot->GetRect().Left();
  matrix->Rotate(angle);
}
```

Good:

```cpp
// Variant 1: Scaled glyph width calculation documented with target units.
if (pdf_glyph_width > 0 && font_glyph_width > 0) {
  // Scale the glyph from its font-defined width to the target PDF width.
  font.setScaleX(scaleX * SkIntToScalar(pdf_glyph_width) / font_glyph_width);
}

// Variant 2: Documented specification-mandated compensation logic.
// Compensate for page rotation per specification so the annotation stays upright.
if ((annot->GetFlags() & pdfium::annotation_flags::kNoRotate) &&
    page->GetPageRotation() != 0) {
  const float offset_x = annot->GetRect().Left();
  matrix->Rotate(angle);
}
```
