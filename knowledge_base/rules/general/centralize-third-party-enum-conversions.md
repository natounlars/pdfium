---
name: pdfium/centralize-third-party-enum-conversions
description: Convert domain enums to third-party types using explicit centralized helpers at API boundaries, and use domain enum constants directly for internal assignments and comparisons
rubric: design
severity: should_fix
---

**Rule.** When passing internal domain enum values to third-party library APIs
(such as FreeType, Skia, or V8), use explicit centralized conversion helper
functions (e.g., an exhaustive switch) instead of scattered static_casts or
relying on matching numeric values. Conversely, for internal domain logic,
variable assignments, parameter passing, and conditional checks, use and compare
against internal domain enum constants directly rather than calling redundant
conversion helpers or converting internal enums to third-party types.

**Why.** Centralizing third-party enum conversions in dedicated helper functions
isolates external dependencies, eliminates fragile assumptions about enum
integer alignment, and ensures compile-time exhaustiveness. For internal PDFium
code, using domain enum constants directly avoids unnecessary conversion
overhead, prevents third-party types from leaking into business logic, and keeps
enum assignments and comparisons clean and direct.

## Examples

Bad:

```cpp
// 1. Relying on matching numeric values instead of an explicit conversion helper:
enum class FontEncoding : uint32_t { kUnicode = 0x756e6963 };
FXFT_Select_Charmap(face, static_cast<FT_Encoding>(encoding));

// 2. Converting internal enum to third-party type for internal comparisons:
if (FtRenderModeFromFontAntiAliasingMode(anti_alias) == FT_RENDER_MODE_LCD) {
  char_width /= 3;
}

// 3. Passing domain enum through conversion helper when assigning or comparing:
FontAntiAliasingMode mode = GetFTRenderMode(FontAntiAliasingMode::kMono);
if (mode == GetFTRenderMode(FontAntiAliasingMode::kNormal)) {
  // ...
}
```

Good:

```cpp
// 1. Explicit helper function mapping internal enum to external library type:
FT_Encoding ToFTEncoding(FontEncoding encoding) {
  switch (encoding) {
    case FontEncoding::kUnicode:
      return FT_ENCODING_UNICODE;
  }
}
FXFT_Select_Charmap(face, ToFTEncoding(encoding));

// 2. Direct comparison against internal enum member:
if (anti_alias == FontAntiAliasingMode::kLcd) {
  char_width /= 3;
}

// 3. Direct assignment and comparison with domain enum constants:
FontAntiAliasingMode mode = FontAntiAliasingMode::kMono;
if (mode == FontAntiAliasingMode::kNormal) {
  // ...
}
```
