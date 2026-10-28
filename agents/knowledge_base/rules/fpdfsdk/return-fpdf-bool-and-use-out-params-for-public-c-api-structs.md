---
name: pdfium/fpdfsdk/return-fpdf-bool-and-use-out-params-for-public-c-api-structs
description: When implementing public FPDF C API functions returning compound structures, return FPDF_BOOL for success or failure and populate result structs via pointer out-parameters
rubric: readability
severity: should_fix
---

**Rule.** In public FPDF SDK C API functions (FPDF_*), return FPDF_BOOL to
signal success or failure and populate result structures (such as FS_RECTF,
FS_MATRIX, FS_POINTF, or FS_QUADPOINTSF) through caller-supplied output pointer
parameters. Do not return struct types by value with fallback sentinel or
zero-filled values.

**Why.** Returning struct values by value makes it impossible for callers to
differentiate between an operation failure (such as an invalid handle, missing
dictionary key, or unparsed stream) and a valid result containing zeroes or
identity values. Using an FPDF_BOOL return code and pointer out-parameters
ensures clear error differentiation and consistency across PDFium's public C
APIs.

## Examples

Bad:

```cpp
FPDF_EXPORT FS_RECTF FPDF_CALLCONV
FPDF_DictionaryGetRect(FPDF_DICTIONARY dictionary, FPDF_BYTESTRING key) {
  const CPDF_Dictionary* dict = CPDFDictFromFPDFDict(dictionary);
  if (!dict) {
    return {0.0f, 0.0f, 0.0f, 0.0f};
  }
  CFX_FloatRect rect = dict->GetRectFor(key);
  return {rect.left, rect.top, rect.right, rect.bottom};
}
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDF_DictionaryGetRect(FPDF_DICTIONARY dictionary,
                       FPDF_BYTESTRING key,
                       FS_RECTF* rect) {
  if (!rect) {
    return false;
  }
  const CPDF_Dictionary* dict = CPDFDictFromFPDFDict(dictionary);
  if (!dict) {
    return false;
  }
  CFX_FloatRect r = dict->GetRectFor(key);
  *rect = {r.left, r.top, r.right, r.bottom};
  return true;
}
```
