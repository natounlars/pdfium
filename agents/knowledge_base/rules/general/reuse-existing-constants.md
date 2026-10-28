---
name: pdfium/reuse-existing-constants
description: Reuse canonical subsystem constants or expose shared spec constants in common headers rather than defining duplicate local constants for limits, capacities, or formats
rubric: design
severity: should_fix
---

**Rule.** Reuse centralized class and subsystem constants (such as domain
limits, palette sizes, or format capacities) instead of declaring duplicate
local or file-scope constants. When a constant represents a value shared across
multiple source files or test suites, or defined by an external format
specification (such as tag lengths, magic markers, header sizes, or offsets),
expose it in the appropriate component header—with a comment citing the
specification—rather than duplicating definitions locally.

**Why.** Duplicating constants across source files or local scopes risks silent
divergence when specifications, buffer sizing, or boundary checks change.
Centralizing constants in owning subsystem headers or canonical classes
maintains a single source of truth, guarantees consistency across translation
units and tests, and provides an authoritative location for spec documentation.

## Examples

Bad:

```cpp
// In renderer or device code:
constexpr size_t kMaxPaletteSize = 256;
FX_ARGB new_palette[kMaxPaletteSize];

// core/fxge/fx_font.cpp
static constexpr size_t kPrefixLength = 6;

// core/fpdfapi/edit/cpdf_fontsubsetter.cpp
static constexpr int kTagLength = 6;

// core/fpdfapi/edit/cpdf_fontsubsetter_embeddertest.cpp
static constexpr size_t kExpectedPrefixLen = 6;
```

Good:

```cpp
// In renderer or device code:
FX_ARGB new_palette[CFX_DIBBase::kPaletteSize];

// core/fxge/fx_font.h
// The length of the font subset prefix, as defined in ISO 32000-1:2008 spec.
inline constexpr size_t kSubsettedFontPrefixLength = 6;

// core/fpdfapi/edit/cpdf_fontsubsetter.cpp
subset_font_name.Reserve(kSubsettedFontPrefixLength +
                         base_font_name.GetLength() + 1);

// core/fpdfapi/edit/cpdf_fontsubsetter_embeddertest.cpp
EXPECT_EQ(first_plus.value(), kSubsettedFontPrefixLength);
```
