---
name: pdfium/fpdfsdk/validate-public-c-api-pointer-and-string-params
description: In public FPDF C API functions, validate scalar and raw string parameters before conversion, and check converted handles for null at function entry
rubric: readability
severity: should_fix
---

**Rule.** In public FPDF C API entry points (`FPDF_*`):
1. Validate trivial scalar arguments (such as `index < 0`, offsets, or buffer sizes) and raw string or buffer pointers (such as `FPDF_BYTESTRING` or `FPDF_WIDESTRING`) with early return guards before converting handles or allocating objects.
2. For opaque handle parameters (such as `FPDF_DOCUMENT` or `FPDF_PAGE`), convert them using `*FromFPDF*` helper functions (such as `CPDFDocumentFromFPDFDocument()`) and explicitly check the resulting pointer for null at function entry, rather than checking the raw handle before conversion or relying on downstream calls to fail implicitly.

**Why.** Failing fast on invalid scalar parameters and null string pointers
avoids unnecessary handle unwrapping, memory allocation, or string helper
crashes (e.g., `WideString::FromUTF16LE()` crashes on `nullptr`). Conversely,
handle conversion helpers safely map `nullptr` handles to `nullptr` pointers;
checking converted handles at function entry avoids redundant pre-conversion
handle checks, prevents fragile implicit failure propagation across calls, and
maintains consistent validation structure across the SDK.

## Examples

Bad:

```cpp
// Bad: Performing handle conversion before checking scalar index bounds.
FPDF_EXPORT FPDF_STRUCTELEMENT_ATTR_VALUE FPDF_CALLCONV
FPDF_StructElement_Attr_GetChildAtIndex(FPDF_STRUCTELEMENT_ATTR_VALUE value,
                                        int index) {
  const CPDF_Array* array =
      ToArray(CPDFObjectFromFPDFStructElementAttrValue(value));
  if (!array || index < 0) {
    return nullptr;
  }
  return FPDFStructElementAttrValueFromCPDFObject(array->GetObjectAt(index));
}

// Bad: Checking raw handle before helper, and missing raw string null check.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFCatalog_SetLanguage(FPDF_DOCUMENT document, FPDF_WIDESTRING language) {
  if (!document) {
    return false;
  }
  CPDF_Document* doc = CPDFDocumentFromFPDFDocument(document);
  doc->GetMutableRoot()->SetNewFor<CPDF_String>(
      "Lang", WideString::FromUTF16LE(language));
  return true;
}
```

Good:

```cpp
// Good: Validate scalar argument before handle conversion.
FPDF_EXPORT FPDF_STRUCTELEMENT_ATTR_VALUE FPDF_CALLCONV
FPDF_StructElement_Attr_GetChildAtIndex(FPDF_STRUCTELEMENT_ATTR_VALUE value,
                                        int index) {
  if (index < 0) {
    return nullptr;
  }
  const auto* array =
      ToArray(CPDFObjectFromFPDFStructElementAttrValue(value));
  if (!array) {
    return nullptr;
  }
  return FPDFStructElementAttrValueFromCPDFObject(array->GetObjectAt(index));
}

// Good: Validate string before conversion, and check converted handle for null.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFCatalog_SetLanguage(FPDF_DOCUMENT document, FPDF_WIDESTRING language) {
  if (!language) {
    return false;
  }
  CPDF_Document* doc = CPDFDocumentFromFPDFDocument(document);
  if (!doc) {
    return false;
  }
  doc->GetMutableRoot()->SetNewFor<CPDF_String>(
      "Lang", WideString::FromUTF16LE(language));
  return true;
}
```
