---
name: pdfium/core/check-stylable-range-for-standard-font-style-decoding
description: When extracting font style modifiers from standard font indices via modulo arithmetic, check the stylable index range rather than testing base root fonts
rubric: correctness
severity: blocking
---

**Rule.** When decoding style modifiers (bold, italic) from a standard font
index using modulo arithmetic (such as index % 4), verify that the index falls
within the stylable range (e.g. index < CFX_StandardFont::kSymbol). Do not guard
the calculation with a predicate that checks only unstyled base font roots (such
as kCourier, kHelvetica, or kTimes), as styled variants will fail the check and
base roots will always produce a remainder of zero.

**Why.** Standard font enums group font families into sets of four consecutive
indices where styled variants have non-zero modulo offsets. Guarding style
extraction with an unstyled base font predicate prevents styled fonts from being
decoded, causing the modulo calculation to always evaluate to normal style.

## Examples

Bad:

```cpp
uint32_t GetStyleFromBaseFont(CFX_StandardFont::Index base_font) {
  uint32_t style = pdfium::kFontStyleNormal;
  // Bug: IsStylableBaseFont only matches unstyled roots (0, 4, 8), so pos is always 0.
  if (IsStylableBaseFont(base_font)) {
    int pos = base_font % 4;
    if (pos == 1 || pos == 2) {
      style |= pdfium::kFontStyleBold;
    }
    if (pos == 2 || pos == 3) {
      style |= pdfium::kFontStyleItalic;
    }
  }
  return style;
}
```

Good:

```cpp
uint32_t GetStyleFromBaseFont(CFX_StandardFont::Index base_font) {
  uint32_t style = pdfium::kFontStyleNormal;
  if (base_font < CFX_StandardFont::kSymbol) {
    int pos = base_font % 4;
    if (pos == 1 || pos == 2) {
      style |= pdfium::kFontStyleBold;
    }
    if (pos == 2 || pos == 3) {
      style |= pdfium::kFontStyleItalic;
    }
  }
  return style;
}
```
