---
name: pdfium/assert-enum-values-individually-not-by-count
description: When mapping or synchronizing public C API constants or enums with internal engine types, static_assert each value pair individually instead of asserting variant counts or using unchecked casts
rubric: readability
severity: should_fix
---

**Rule.** When mapping, casting, forwarding, or synchronizing public C API
constants and enums (such as FPDF_* or FXCT_* flags and mode values) with
internal engine C++ enums, classes, or Mask<Enum> bit flags, validate
correspondence by adding static_assert statements for each individual value pair
directly (e.g., static_assert(FPDF_FLAG == Enum::kFlag)). Do not rely on
implicit or unchecked numeric casts across the public boundary, and do not rely
on total variant count assertions (such as kVariantsCount == COUNT). When
declaring synchronized types or conversion functions, explicitly document that
definitions maintain a 1:1 mapping and name the corresponding internal type.

**Why.** Public C API constants and internal engine enums are defined in
separate headers and can easily drift out of sync or be reordered independently.
Asserting only total variant counts fails to catch value mismatches or
reordering and pollutes public headers with artificial count constants, while
implicit or unchecked casts mask discrepancies. Individual compile-time
static_assert checks guarantee exact numeric equivalence at build time, while
1:1 mapping comments make synchronization invariants explicit.

## Examples

Bad:

```cpp
// Variant 1: Count-based assertion and artificial count constant in public header.
// In public header:
typedef enum {
  FPDF_RENDERERTYPE_AGG = 0,
  FPDF_RENDERERTYPE_SKIA = 1,
  FPDF_RENDERER_TYPE_VARIANTS_COUNT = 2,
} FPDF_RENDERER_TYPE;

// In source:
static_assert(
    static_cast<int>(CFX_DefaultRenderDevice::RendererType::kVariantsCount) ==
    FPDF_RENDERER_TYPE_VARIANTS_COUNT);

// Variant 2: Forwarding public flags to Mask<Enum> without compile-time verification.
bool FPDF_SaveAsCopy(FPDF_DOCUMENT doc, FPDF_FILEWRITE* writer, FPDF_DWORD flags) {
  CPDF_Creator file_maker(pDoc);
  return file_maker.Create(
      Mask<CPDF_Creator::CreateFlags>::FromUnderlyingUnchecked(flags), version);
}
```

Good:

```cpp
// Variant 1: Assert each enum value pair individually and document 1:1 mapping.
// In public header:
typedef enum {
  FPDF_RENDERERTYPE_AGG = 0,
  FPDF_RENDERERTYPE_SKIA = 1,
} FPDF_RENDERER_TYPE;

// In source:
// Definitions are mapped 1:1 to CFX_DefaultRenderDevice::RendererType.
static_assert(static_cast<int>(CFX_GEModule::RendererType::kAgg) ==
              FPDF_RENDERERTYPE_AGG);
static_assert(static_cast<int>(CFX_GEModule::RendererType::kSkia) ==
              FPDF_RENDERERTYPE_SKIA);

// Variant 2: Assert each public flag equals its internal enum value.
static_assert(FPDF_INCREMENTAL == CPDF_Creator::CreateFlags::kIncremental);
static_assert(FPDF_NO_INCREMENTAL == CPDF_Creator::CreateFlags::kNoOriginal);
static_assert(FPDF_REMOVE_SECURITY == CPDF_Creator::CreateFlags::kRemoveSecurity);

bool FPDF_SaveAsCopy(FPDF_DOCUMENT doc, FPDF_FILEWRITE* writer, FPDF_DWORD flags) {
  CPDF_Creator file_maker(pDoc);
  return file_maker.Create(
      Mask<CPDF_Creator::CreateFlags>::FromUnderlyingUnchecked(flags), version);
}
```
