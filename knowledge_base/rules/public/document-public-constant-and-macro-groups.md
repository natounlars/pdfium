---
name: pdfium/public/document-public-constant-and-macro-groups
description: When adding or modifying constants, flags, macros, or enums in public/*.h, provide embedder-focused doc comments explaining their purpose rather than leaving them undocumented or only tagged experimental
rubric: readability
severity: should_fix
---

**Rule.** In public API headers (`public/*.h`), document all constants, flags,
macros, and enum definitions with clear, embedder-focused comments explaining
their purpose, effect, and concrete capabilities (e.g. naming target types like
`FPDF_BITMAP` or citing PDF specification tables) rather than leaving them
undocumented, vaguely described, or only tagged with `// Experimental API.`.
Additionally, place item-specific notes (such as deprecation notices, mutual
exclusivity rules, and `TODO`s) directly above the relevant definition rather
than bundling them into a monolithic block comment.

**Why.** Public C API headers serve as the primary contract and documentation
reference for external embedders. Leaving flags or constants undocumented or
relying solely on `// Experimental API.` tags leaves callers uncertain of their
behavior and effect, while vague descriptions or bundled group comments obscure
individual flag constraints and target capabilities.

## Examples

Bad:

```cpp
// Variant 1: Flag with only an experimental tag and no explanation of purpose
// Experimental.
#define FPDF_SUBSET_NEW_FONTS (1 << 3)

// Variant 2: Vague internal description for public enum configuration
// Selection of library used for internal core rendering.
typedef enum {
  FPDF_RENDERERTYPE_AGG = 0,
  FPDF_RENDERERTYPE_SKIA = 1,
} FPDF_RENDERER_TYPE;

// Variant 3: Bundling item-specific notes into a monolithic block comment
// Flags for FPDF_SaveAsCopy().
// Avoid using FPDF_INCREMENTAL | FPDF_NO_INCREMENTAL or
// FPDF_REMOVE_SECURITY_DEPRECATED, which are equivalent. Callers should use
// FPDF_REMOVE_SECURITY instead.
// TODO(crbug.com/42270430): Remove FPDF_REMOVE_SECURITY_DEPRECATED.
#define FPDF_INCREMENTAL (1 << 0)
#define FPDF_NO_INCREMENTAL (1 << 1)
#define FPDF_REMOVE_SECURITY_DEPRECATED 3
#define FPDF_REMOVE_SECURITY (1 << 2)
```

Good:

```cpp
// Variant 1: Experimental flag with doc comment explaining purpose and effect
// Experimental. Subsets any embedded font files for new text objects added to
// the document.
#define FPDF_SUBSET_NEW_FONTS (1 << 3)

// Variant 2: Specific embedder-focused description naming concrete targets
// Selection of 2D graphics library to use for rendering to FPDF_BITMAPs.
typedef enum {
  FPDF_RENDERERTYPE_AGG = 0,
  FPDF_RENDERERTYPE_SKIA = 1,
} FPDF_RENDERER_TYPE;

// Variant 3: Item-specific notes attached directly to their definitions
// Flags for FPDF_SaveAsCopy().
// FPDF_INCREMENTAL and FPDF_NO_INCREMENTAL cannot be used together.
#define FPDF_INCREMENTAL (1 << 0)
#define FPDF_NO_INCREMENTAL (1 << 1)
// Deprecated. Use FPDF_REMOVE_SECURITY instead.
// TODO(crbug.com/42270430): Remove FPDF_REMOVE_SECURITY_DEPRECATED.
#define FPDF_REMOVE_SECURITY_DEPRECATED 3
#define FPDF_REMOVE_SECURITY (1 << 2)
```
