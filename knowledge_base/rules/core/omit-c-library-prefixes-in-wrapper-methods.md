---
name: pdfium/core/omit-c-library-prefixes-in-wrapper-methods
description: When declaring member functions on C++ wrapper classes for external C libraries, omit redundant library acronym prefixes like FT from method names
rubric: readability
severity: nit
---

**Rule.** Do not retain external C library name or acronym prefixes (such as
`FT` for FreeType or `Png` for libpng) in member function names of C++ wrapper
and adapter classes. Use concise, idiomatic method names (such as `LoadGlyph`
instead of `LoadFTGlyph` or `ReadHeader` instead of `ReadPngHeader`) that
reflect the operation directly.

**Why.** The enclosing C++ class scope (such as `CFX_Face` or
`LibpngPngContext`) already establishes the context that it encapsulates the
underlying C library, making library acronym prefixes in member function names
redundant and inconsistent with C++ naming conventions.

## Examples

Bad:

```cpp
class CFX_Face {
 public:
  int LoadFTGlyph(FT_UInt glyph_index, FT_Int32 args);
  bool GetFTFontMetrics(FXFT_FaceRec* face_rec);
};
```

Good:

```cpp
class CFX_Face {
 public:
  int LoadGlyph(uint32_t glyph_index, FT_Int32 args);
  bool GetFontMetrics(FXFT_FaceRec* face_rec);
};
```
