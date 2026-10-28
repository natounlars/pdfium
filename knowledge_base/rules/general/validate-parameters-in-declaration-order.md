---
name: pdfium/validate-parameters-in-declaration-order
description: When validating, unwrapping, or null-checking function parameters at function entry, evaluate them in their declared parameter list order when independent.
rubric: readability
severity: should_fix
---

**Rule.** When validating, unwrapping, or null-checking function parameters at
the start of a function, check them in the order they are declared in the
parameter list when their evaluation order is independent. Do not reorder
parameter unwrappers or guard checks arbitrarily unless an earlier check is
required for safety or to fail fast on trivial scalar inputs.

**Why.** Checking parameters in their declared order maintains consistency with
the function signature and makes the function prologue predictable and intuitive
to read.

## Examples

Bad:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFFormObj_RemoveObject(FPDF_PAGEOBJECT form_object,
                         FPDF_PAGEOBJECT page_object) {
  CPDF_PageObject* cpage_object =
      CPDFPageObjectFromFPDFPageObject(page_object);
  if (!cpage_object) {
    return false;
  }

  auto* object_holder =
      MutableCPDFPageObjHolderFromFPDFFormObject(form_object);
  if (!object_holder) {
    return false;
  }
  // ...
}
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFFormObj_RemoveObject(FPDF_PAGEOBJECT form_object,
                         FPDF_PAGEOBJECT page_object) {
  auto* object_holder =
      MutableCPDFPageObjHolderFromFPDFFormObject(form_object);
  if (!object_holder) {
    return false;
  }

  CPDF_PageObject* cpage_object =
      CPDFPageObjectFromFPDFPageObject(page_object);
  if (!cpage_object) {
    return false;
  }
  // ...
}
```
