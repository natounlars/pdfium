---
name: pdfium/public/document-getters-for-auto-calculated-public-api-attributes
description: In public C API header comments, when documenting creation or configuration functions with auto-calculated or defaulted attributes, cross-reference the corresponding getter function
rubric: readability
severity: nit
---

**Rule.** In public C API header doc comments (public/*.h), when describing
creation, factory, or configuration functions where an attribute or property can
be auto-calculated, defaulted, or derived (such as bitmap stride or dimensions),
cross-reference the corresponding getter function (e.g.,
FPDFBitmap_GetStride()). Ensure embedders and callers know how to query the
resulting value from the created handle.

**Why.** Public C API handles are opaque, so callers cannot directly inspect
internal fields or computed attributes. Cross-referencing query and getter
functions in documentation for factory and configuration APIs prevents embedders
from making incorrect assumptions about defaulted or auto-calculated values.

## Examples

Bad:

```cpp
//          stride      -   Number of bytes for each scan line. When the value is 0,
//                          FPDFBitmap_CreateEx() will automatically calculate
//                          the appropriate value using |width| and |format|.
FPDF_EXPORT FPDF_BITMAP FPDF_CALLCONV
FPDFBitmap_CreateEx(int width, int height, int format, void* first_scan, int stride);
```

Good:

```cpp
//          stride      -   Number of bytes for each scan line. When the value is 0,
//                          FPDFBitmap_CreateEx() will automatically calculate
//                          the appropriate value using |width| and |format|.
//                          It is recommended to use FPDFBitmap_GetStride() to get
//                          the stride value.
FPDF_EXPORT FPDF_BITMAP FPDF_CALLCONV
FPDFBitmap_CreateEx(int width, int height, int format, void* first_scan, int stride);
```
