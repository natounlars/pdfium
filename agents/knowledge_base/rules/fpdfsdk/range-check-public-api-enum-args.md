---
name: pdfium/fpdfsdk/range-check-public-api-enum-args
description: When accepting integer arguments in public FPDF API functions, range-check them against valid constant bounds before casting to internal enums
rubric: safety
severity: blocking
---

**Rule.** In public C API entry points (FPDF_EXPORT), validate and range-check
all integer parameters representing enum constants against their minimum and
maximum allowed values before casting them to internal C++ enum types or using
them to index lookup tables. Return an error indicator (such as 0, FALSE, or
nullptr) when an input value is out of range.

**Why.** Public C API entry points receive unvalidated integer inputs directly
from external callers. Casting out-of-range integer values to internal enums
without prior range checks leads to undefined behavior and out-of-bounds memory
accesses when those enums are used as table or array indices.

## Examples

Bad:

```cpp
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFAnnot_GetFormAdditionalActionJavaScript(FPDF_FORMHANDLE hHandle,
                                            FPDF_ANNOTATION annot,
                                            int event,
                                            FPDF_WCHAR* buffer,
                                            unsigned long buflen) {
  const CPDF_FormField* pFormField = GetFormField(hHandle, annot);
  if (!pFormField) {
    return 0;
  }
  // Unchecked cast: out-of-range integer leads to out-of-bounds table read.
  auto type = static_cast<CPDF_AAction::AActionType>(event);
  CPDF_AAction additional_action = pFormField->GetAdditionalAction();
  CPDF_Action action = additional_action.GetAction(type);
  return Utf16EncodeMaybeCopyAndReturnLength(
      action.GetJavaScript(),
      UNSAFE_BUFFERS(SpanFromFPDFApiArgs(buffer, buflen)));
}
```

Good:

```cpp
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFAnnot_GetFormAdditionalActionJavaScript(FPDF_FORMHANDLE hHandle,
                                            FPDF_ANNOTATION annot,
                                            int event,
                                            FPDF_WCHAR* buffer,
                                            unsigned long buflen) {
  const CPDF_FormField* pFormField = GetFormField(hHandle, annot);
  if (!pFormField) {
    return 0;
  }
  if (event < FPDF_ANNOT_AACTION_KEY_STROKE ||
      event > FPDF_ANNOT_AACTION_CALCULATE) {
    return 0;
  }
  auto type = static_cast<CPDF_AAction::AActionType>(event);
  CPDF_AAction additional_action = pFormField->GetAdditionalAction();
  CPDF_Action action = additional_action.GetAction(type);
  return Utf16EncodeMaybeCopyAndReturnLength(
      action.GetJavaScript(),
      UNSAFE_BUFFERS(SpanFromFPDFApiArgs(buffer, buflen)));
}
```
