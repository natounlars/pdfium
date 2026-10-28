---
name: pdfium/core/guard-against-zero-font-size-before-division
description: When dividing by a text object's font size or converting text positions to glyph units, guard against zero font size to prevent division by zero
rubric: correctness
severity: should_fix
---

**Rule.** When performing calculations that divide by a text object's font size
(such as GetFontSize()), verify that the font size is non-zero before dividing.
Guard against zero font size with an early return or bailout condition rather
than assuming font sizes are strictly positive.

**Why.** In PDF documents and PDFium APIs, font sizes can legally be zero (for
example, from '/FontName 0 Tf' operators in content streams or via
FPDFPageObj_NewTextObj(..., 0.0f)). Dividing by font_size without a zero check
causes floating-point division by zero and produces invalid NaN or Inf
coordinates and kerning values.

## Examples

Bad:

```cpp
float font_size = GetFontSize();
for (auto& item : items) {
  item.kerning = (item.current_pos - item.next_pos) * 1000 / font_size;
}
```

Good:

```cpp
float font_size = GetFontSize();
if (font_size == 0.0f) {
  return false;
}
for (auto& item : items) {
  item.kerning = (item.current_pos - item.next_pos) * 1000 / font_size;
}
```
