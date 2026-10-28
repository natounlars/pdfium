---
name: pdfium/public/keep-public-c-api-types-unconditional
description: 'When defining public C API enums or configuration structs in public/, keep definitions unconditional and validate supported options at runtime instead of using #ifdef'
rubric: readability
severity: should_fix
---

**Rule.** Do not conditionally compile (#ifdef, #if defined(...)) public C API
enum values, constants, or configuration struct members in public/ headers based
on internal build features. Keep public enum and struct definitions
unconditional across all build configurations, and validate or reject
unsupported options at runtime in the implementation layer.

**Why.** Conditionally compiling public API types introduces build-dependent
header definitions and ABI incompatibilities for external embedders.
Unconditional definitions maintain a consistent public API surface and allow
PDFium to gracefully return error codes or fallback behaviors at runtime when an
unsupported configuration is requested.

## Examples

Bad:

```cpp
typedef enum {
  FPDF_RENDERERTYPE_AGG = 0,
#if defined(_SKIA_SUPPORT_)
  FPDF_RENDERERTYPE_SKIA = 1,
#endif
} FPDF_RENDERER_TYPE;
```

Good:

```cpp
typedef enum {
  FPDF_RENDERERTYPE_AGG = 0,
  FPDF_RENDERERTYPE_SKIA = 1,
} FPDF_RENDERER_TYPE;
```
