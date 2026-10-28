---
name: pdfium/core/encapsulate-low-level-third-party-operations
description: When wrapping low-level third-party C library records or handles, encapsulate complete multi-step operations within the wrapper class instead of exposing raw record accessors
rubric: design
severity: should_fix
---

**Rule.** When designing C++ wrapper classes around low-level third-party
library handles or records (such as FreeType's `FT_Face` in `CFX_Face`),
encapsulate complete multi-step domain operations directly within the wrapper
class. Avoid exposing raw record getters (such as `GetRecGlyph()`), intermediate
configuration methods, or requiring callers to coordinate sequences of low-level
library calls.

**Why.** Exposing raw library records or piecemeal configuration methods leaks
third-party implementation details into client code and prevents internal state
from being made private. Encapsulating end-to-end operations in the wrapper
keeps the class interface cohesive, enforces invariants internally, and
decouples calling code from third-party library details.

## Examples

Bad:

```cpp
// In CFX_Face header:
FT_GlyphSlot GetRecGlyph();
int SetCharSize(int char_width, int char_height, int hdpi, int vdpi);

// In CFX_Font caller:
std::optional<FX_RECT> CFX_Font::GetGlyphBBox(uint32_t glyph_index) {
  if (face_->IsTricky()) {
    face_->SetCharSize(0, 1000 * 64, 72, 72);
    face_->LoadGlyph(glyph_index, /*scale=*/true);
    FT_Get_Glyph(face_->GetRecGlyph(), &glyph);
    // ... calculate bbox from raw glyph ...
  }
}
```

Good:

```cpp
// In CFX_Face header:
std::optional<FX_RECT> GetFontGlyphBBox(uint32_t glyph_index);

// In CFX_Font caller:
std::optional<FX_RECT> CFX_Font::GetGlyphBBox(uint32_t glyph_index) {
  return face_->GetFontGlyphBBox(glyph_index);
}
```
