---
name: pdfium/fpdfsdk/validate-signed-dimensions-before-unsigned-out-param
description: When assigning signed internal dimensions or coordinates to unsigned public API output parameters, validate non-negativity and return false on negative values to prevent integer wrap-around
rubric: correctness
severity: should_fix
---

**Rule.** In public API entry points (`fpdfsdk/`), validate that internal signed
integer dimensions, coordinates, or sizes (such as `CFX_Size` or
`GetPixelWidth()`) are non-negative before assigning them to unsigned output
parameters (`unsigned int*` or `unsigned long*`). Return `false` or `0` on
negative values rather than allowing signed-to-unsigned conversion wrap-around
to produce large positive numbers.

**Why.** Internal geometry and dimension structures like `CFX_Size` store signed
integers that may be negative when uninitialized or invalid. Assigning negative
signed values directly to unsigned public API output parameters causes implicit
sign-conversion wrap-around to large unsigned values (e.g. `UINT_MAX`), exposing
corrupt dimensions to external API callers.

## Examples

Bad:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetImagePixelSize(FPDF_PAGEOBJECT image_object,
                               unsigned int* width,
                               unsigned int* height) {
  auto* pImgObj = CPDFImageObjectFromFPDFPageObject(image_object);
  if (!pImgObj || !width || !height) {
    return false;
  }
  const CFX_Size maskSize = pImgObj->GetMaskSize();
  if (maskSize.width == 0 && maskSize.height == 0) {
    return false;
  }
  *width = maskSize.width;
  *height = maskSize.height;
  return true;
}
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetImagePixelSize(FPDF_PAGEOBJECT image_object,
                               unsigned int* width,
                               unsigned int* height) {
  auto* pImgObj = CPDFImageObjectFromFPDFPageObject(image_object);
  if (!pImgObj || !width || !height) {
    return false;
  }
  const CFX_Size& maskSize = pImgObj->GetMaskSize();
  if (maskSize.width <= 0 || maskSize.height <= 0) {
    return false;
  }
  *width = maskSize.width;
  *height = maskSize.height;
  return true;
}
```
