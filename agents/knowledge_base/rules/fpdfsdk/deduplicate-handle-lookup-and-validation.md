---
name: pdfium/fpdfsdk/deduplicate-handle-lookup-and-validation
description: When implementing public API entry points requiring multi-step handle unwrapping or object validation, extract and reuse shared helper functions rather than duplicating boilerplate lookups
rubric: design
severity: should_fix
---

**Rule.** Do not duplicate multi-step handle unwrapping, dictionary retrieval,
and widget or object lookup sequences across public API functions (FPDF_*).
Extract and reuse shared helper functions (such as GetWidgetOfTypes()) to
perform chained handle resolution and intermediate null checks.

**Why.** Repeating multi-step lookup and validation chains across multiple API
entry points creates boilerplate duplication and increases the risk of
inconsistent error checking or missed validation steps. Consolidating unwrapping
logic into dedicated helper functions keeps API entry points concise and ensures
uniform handle validation.

## Examples

Bad:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFAnnot_GetFontColor(FPDF_FORMHANDLE hHandle,
                       FPDF_ANNOTATION annot,
                       unsigned int* R,
                       unsigned int* G,
                       unsigned int* B) {
  if (!R || !G || !B) {
    return false;
  }
  CPDFSDK_InteractiveForm* pForm = FormHandleToInteractiveForm(hHandle);
  if (!pForm) {
    return false;
  }
  const CPDF_Dictionary* pAnnotDict = GetAnnotDictFromFPDFAnnotation(annot);
  if (!pAnnotDict) {
    return false;
  }
  CPDF_InteractiveForm* pPDFForm = pForm->GetInteractiveForm();
  CPDF_FormControl* pFormControl = pPDFForm->GetControlByDict(pAnnotDict);
  if (!pFormControl) {
    return false;
  }
  CPDFSDK_Widget* pWidget = pForm->GetWidget(pFormControl);
  if (!pWidget) {
    return false;
  }
  // Read font color from pWidget...
  return true;
}
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFAnnot_GetFontColor(FPDF_FORMHANDLE hHandle,
                       FPDF_ANNOTATION annot,
                       unsigned int* R,
                       unsigned int* G,
                       unsigned int* B) {
  if (!R || !G || !B) {
    return false;
  }
  const CPDFSDK_Widget* widget = GetWidgetOfTypes(hHandle, annot, {});
  if (!widget) {
    return false;
  }
  // Read font color from widget...
  return true;
}
```
