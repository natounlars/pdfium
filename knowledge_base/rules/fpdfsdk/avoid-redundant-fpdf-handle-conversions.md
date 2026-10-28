---
name: pdfium/fpdfsdk/avoid-redundant-fpdf-handle-conversions
description: When implementing public FPDF SDK wrappers, convert FPDF handles to internal CPDF objects once at function entry and reuse the converted pointer
rubric: readability
severity: should_fix
---

**Rule.** In `fpdfsdk` wrapper functions, convert public `FPDF_*` handles to
internal `CPDF_*` or `CFX_*` objects once at function entry and reuse the
converted pointer throughout the function body. Avoid repeatedly converting the
same handle across multiple statements or introducing single-use compound
conversion helpers.

**Why.** Converting handles once at the start of an SDK wrapper avoids duplicate
conversion overhead and redundant boilerplate. It also prevents proliferating
single-use helper functions when member methods on the converted internal object
can be accessed directly.

## Examples

Bad:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFFormObj_RemoveObject(FPDF_PAGEOBJECT form_object,
                         FPDF_PAGEOBJECT page_object) {
  // Anti-pattern: using redundant single-use conversion helpers and re-converting the same handle.
  auto* object_holder = MutableCPDFPageObjHolderFromFPDFFormObject(form_object);
  if (!object_holder) {
    return false;
  }
  // ...
  CPDF_PageObject* cform_page_object =
      CPDFPageObjectFromFPDFPageObject(form_object);
  if (cform_page_object) {
    cform_page_object->SetDirty(true);
  }
  return true;
}
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFFormObj_RemoveObject(FPDF_PAGEOBJECT form_object,
                         FPDF_PAGEOBJECT page_object) {
  // Convert handle once at entry and reuse the resulting internal pointer.
  CPDF_PageObject* cform_page_object =
      CPDFPageObjectFromFPDFPageObject(form_object);
  if (!cform_page_object) {
    return false;
  }
  CPDF_FormObject* form_obj = cform_page_object->AsForm();
  if (!form_obj) {
    return false;
  }
  CPDF_PageObjectHolder* object_holder = form_obj->form();
  if (!object_holder) {
    return false;
  }
  // ...
  cform_page_object->SetDirty(true);
  return true;
}
```
