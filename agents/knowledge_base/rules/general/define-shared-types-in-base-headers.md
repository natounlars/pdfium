---
name: pdfium/define-shared-types-in-base-headers
description: 'When declaring shared enums or types used by utility functions or multiple classes, place them in common base headers to avoid inverted #include dependencies'
rubric: design
severity: should_fix
---

**Rule.** Define shared enums, constants, and data types in the lowest-level
common base header required by utility functions and callers rather than in
specialized or derived class headers. Never #include a higher-level or
specialized class header in a base utility header solely to import a shared enum
or type.

**Why.** Placing shared types in specialized class headers forces lower-level
utility headers to include higher-level components, violating subsystem layering
and introducing inverted or circular #include dependencies. Defining shared
types in base or dedicated type headers ensures unidirectional header
hierarchies and reduces compilation coupling.

## Examples

Bad:

```cpp
// In fx_font.h (base utility header):
#include "core/fxge/cfx_face.h"  // Inverted dependency: cfx_face.h depends on fx_font.h.

FX_RECT GetGlyphsBBox(pdfium::span<const TextGlyphPos> glyphs,
                      FontAntiAliasingMode anti_alias);
```

Good:

```cpp
// In fx_font.h (base utility header):
enum class FontAntiAliasingMode : int {
  kNormal,
  kLight,
  kMono,
  kLcd,
  kLcdV,
  kSdf,
  kMax,
};

FX_RECT GetGlyphsBBox(pdfium::span<const TextGlyphPos> glyphs,
                      FontAntiAliasingMode anti_alias);
```
