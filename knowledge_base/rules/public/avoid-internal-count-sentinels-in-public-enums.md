---
name: pdfium/public/avoid-internal-count-sentinels-in-public-enums
description: When defining public API enums or constant groups in public/*.h, omit internal sentinels, count macros, and unused constants, or explicitly document sentinels as invalid arguments
rubric: design
severity: should_fix
---

**Rule.** Do not expose internal helper constants, sentinel enum values (such as
`_COUNT`, `_MAX`, `_LAST`, or variant counts), unused action/type constants, or
duplicate definitions in public API headers (`public/*.h`). Restrict public
headers strictly to constants and enum values that are valid, supported, and
meaningful for external embedders, keeping internal bounds and sentinels in
internal headers (`core/`, `fpdfsdk/`). If an internal count or sentinel macro
sharing a common prefix (e.g. `FPDF_FOO_*`) must be declared in a public header,
explicitly document in the accompanying function comments that it is not a valid
parameter value.

**Why.** Public headers define PDFium's stable C API contract for external
embedders. Exposing internal sentinels, unsupported action types, or duplicate
constants pollutes the public interface, risks misguiding embedders into relying
on non-options (such as passing a `_COUNT` sentinel where a valid option is
expected), and creates unnecessary maintenance and ABI compatibility overhead
across releases.

## Examples

Bad:

```cpp
// 1. Enum with internal count sentinel:
typedef enum {
  FPDF_RENDERERTYPE_AGG = 0,
#if defined(_SKIA_SUPPORT_)
  FPDF_RENDERERTYPE_SKIA = 1,
#endif
  FPDF_RENDERER_TYPE_VARIANTS_COUNT = 3,
} FPDF_RENDERER_TYPE;

// 2. Exposing internal count macro under same prefix without documenting it is invalid:
#define FPDF_ANNOT_AACTION_KEY_STROKE 12
#define FPDF_ANNOT_AACTION_FORMAT 13
#define FPDF_ANNOT_AACTION_VALIDATE 14
#define FPDF_ANNOT_AACTION_CALCULATE 15
#define FPDF_ANNOT_AACTION_COUNT 16

//    event       -   event type, one of the FPDF_ANNOT_AACTION_* values.
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFAnnot_GetFormAdditionalActionJavaScript(FPDF_FORMHANDLE hHandle,
                                            FPDF_ANNOTATION annot,
                                            int event,
                                            FPDF_WCHAR* buffer,
                                            unsigned long buflen);
```

Good:

```cpp
// 1. Public enum restricted strictly to valid embedder options:
typedef enum {
  FPDF_RENDERERTYPE_AGG = 0,
#if defined(_SKIA_SUPPORT_)
  FPDF_RENDERERTYPE_SKIA = 1,
#endif
} FPDF_RENDERER_TYPE;

// 2. Omit internal count macros, exposing only supported action constants:
#define FPDF_ANNOT_AACTION_KEY_STROKE 12
#define FPDF_ANNOT_AACTION_FORMAT 13
#define FPDF_ANNOT_AACTION_VALIDATE 14
#define FPDF_ANNOT_AACTION_CALCULATE 15

//    event       -   event type, one of the FPDF_ANNOT_AACTION_* values.
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFAnnot_GetFormAdditionalActionJavaScript(FPDF_FORMHANDLE hHandle,
                                            FPDF_ANNOTATION annot,
                                            int event,
                                            FPDF_WCHAR* buffer,
                                            unsigned long buflen);
```
