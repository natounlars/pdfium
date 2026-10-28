---
name: pdfium/core/prefer-standard-types-over-third-party-typedefs
description: When defining interfaces or wrapper methods interacting with third-party libraries, use standard types and internal enums instead of third-party typedefs, bitflags, or constants
rubric: design
severity: should_fix
---

**Rule.** In PDFium class interfaces, method signatures, and internal callers
interacting with third-party libraries (such as FreeType, libopenjpeg, libjpeg,
libpng, or LCMS), use standard C++ types (such as uint32_t, int, or size_t) and
internal abstraction enums or booleans (such as FontAntiAliasingMode or bool
scale) instead of exposing third-party C library typedefs (such as FT_UInt,
FT_Long, png_uint_32, or OPJ_UINT32) or raw third-party bitflags and constants
(such as FT_LOAD_*, FT_RENDER_MODE_*, OPJ_*, or CMS_*). Restrict conversions to
and from third-party types, flags, and headers to localized adapter
implementations, and use standard snake_case naming for parameters.

**Why.** Exposing backend-specific types, bitflags, and constants leaks
third-party implementation details across abstraction layers and forces
higher-level modules (such as core/fpdfapi) to depend on external library
headers. Encapsulating third-party typedefs and constants within internal
adapter implementations keeps PDFium's domain APIs clean, uniform, and decoupled
from underlying C library headers, simplifying maintenance and future backend
refactoring.

## Examples

Bad:

```cpp
// In core/fpdfapi/font/cpdf_simplefont.cpp:
#include "core/fxge/freetype/fx_freetype.h"

// Leaking third-party typedefs in class interfaces:
int LoadGlyph(FT_UInt glyphindex, FT_Int32 flags);

// Leaking raw third-party bitflags and constants to callers:
face->LoadGlyph(glyph_index, FT_LOAD_NO_SCALE | FT_LOAD_IGNORE_GLOBAL_ADVANCE_WIDTH);
int anti_alias = GetFTRenderMode(AARenderMode::kMONO);
```

Good:

```cpp
// Using standard types and snake_case naming in class interfaces:
int LoadGlyph(uint32_t glyph_index, int32_t flags);

// Using high-level domain options and internal abstraction enums:
face->LoadGlyph(glyph_index, /*scale=*/false);
FontAntiAliasingMode anti_alias = FontAntiAliasingMode::kMono;
```
