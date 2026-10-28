---
name: pdfium/name-conversion-functions-target-from-source
description: When defining conversion, mapping, or buffer population functions, explicitly include both destination and source types or formats in the function name
rubric: readability
severity: should_fix
---

**Rule.** Name type, enum, buffer, and bitmap conversion or population functions
explicitly with both destination and source types or formats (e.g.,
TargetTypeFromSourceType(), PopulateTargetFromSource()). Avoid vague GetTarget()
getters for standalone conversions, and do not omit the required destination
format (e.g., PopulateFromSource()) or truncate descriptive type names solely to
avoid line wraps.

**Why.** Explicit names identifying both target and source formats make
transformation direction, preconditions, and types immediately clear at
declaration and call sites. Omitting the destination format or using vague
getter prefixes obscures expected buffer contracts and input dependencies.

## Examples

Bad:

```cpp
// Vague getter name and abbreviated types to avoid line wrapping.
int GetFTRenderMode(AARenderMode mode);

SkFont GetSkFont(const CFX_Font* font);

// Omits the required destination format (8bpp mask).
void CFX_DIBitmap::PopulateFrom1bppSpan(pdfium::span<const uint8_t> src_span,
                                        uint32_t src_pitch);
```

Good:

```cpp
// Explicit TargetTypeFromSourceType identifying both source and target.
FT_Render_Mode FtRenderModeFromFontAntiAliasingMode(
    FontAntiAliasingMode mode);

SkFont SkFontFromCFXFont(const CFX_Font* font);

// Explicitly names both destination and source formats.
void CFX_DIBitmap::Populate8bppMaskFrom1bppSpan(
    pdfium::span<const uint8_t> src_span,
    uint32_t src_pitch);
```
