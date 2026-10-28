---
name: pdfium/fpdfsdk/avoid-calling-public-apis-from-public-api-implementations
description: In public API implementations (fpdfsdk/), do not call other public FPDF_* functions; use internal C++ objects or shared helpers instead
rubric: design
severity: should_fix
---

**Rule.** In public FPDF API implementations (`fpdfsdk/`), do not call public
API functions (such as `FPDF_*`) from within other public API functions.
Instead, operate directly on internal core C++ objects (such as `CPDF_*` or
`CFX_*`) and extract shared logic, validation, or type conversions into internal
helper functions (such as in `cpdfsdk_helpers.h`).

**Why.** Calling public C API entry points from within other public
implementations introduces unnecessary roundtrip handle conversions, creates
tight coupling between separate public endpoints, and bypasses direct access to
internal C++ classes.

## Examples

Bad:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_SetBitmap(FPDF_PAGEOBJECT image_object,
                       FPDF_BITMAP bitmap) {
  // Calling public FPDF API from inside another public API implementation:
  FPDF_BITMAP new_bitmap =
      FPDFBitmap_CreateEx(width, height, format, nullptr, 0);
  auto cfx_dibitmap = pdfium::WrapRetain(
      CFXDIBitmapFromFPDFBitmap(new_bitmap));
  // ...
}
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_SetBitmap(FPDF_PAGEOBJECT image_object,
                       FPDF_BITMAP bitmap) {
  // Convert format and operate directly on internal CFX_DIBitmap:
  FXDIB_Format fx_format = FXDIBFormatFromFPDFFormat(format);
  if (fx_format == FXDIB_Format::kInvalid) {
    return false;
  }
  auto cfx_dibitmap = pdfium::MakeRetain<CFX_DIBitmap>();
  if (!cfx_dibitmap->Create(width, height, fx_format)) {
    return false;
  }
  // ...
}
```
