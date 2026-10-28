---
name: pdfium/fpdfsdk/wrap-owning-c-api-handles-in-unique-ptr
description: When implementing ownership-taking public C API wrappers, wrap converted handle objects in std::unique_ptr before validating other arguments or early-returning
rubric: safety
severity: should_fix
---

**Rule.** In public C API wrapper functions that take ownership of a raw handle
parameter, wrap the converted object in std::unique_ptr immediately after
validating its non-null status and before validating other arguments (such as
destination pages or indices). Do not return early on subsequent argument checks
without first wrapping the owned object in a smart pointer.

**Why.** Public C API functions that accept raw handles and take ownership
transfer lifetime management from the external caller to PDFium. If other
arguments fail validation and trigger an early return before the object is
placed in a managing std::unique_ptr, the transferred object is leaked on error
paths.

## Examples

Bad:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPage_InsertObjectAtIndex(FPDF_PAGE page,
                             FPDF_PAGEOBJECT page_object,
                             size_t index) {
  CPDF_Page* cpage = CPDFPageFromFPDFPage(page);
  if (!IsPageObject(cpage)) {
    return false;  // Leaks page_object because caller transferred ownership.
  }

  CPDF_PageObject* cpage_object =
      CPDFPageObjectFromFPDFPageObject(page_object);
  if (!cpage_object) {
    return false;
  }
  std::unique_ptr<CPDF_PageObject> page_obj_holder(cpage_object);
  return cpage->InsertPageObjectAtIndex(index, std::move(page_obj_holder));
}
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPage_InsertObjectAtIndex(FPDF_PAGE page,
                             FPDF_PAGEOBJECT page_object,
                             size_t index) {
  CPDF_PageObject* cpage_object =
      CPDFPageObjectFromFPDFPageObject(page_object);
  if (!cpage_object) {
    return false;
  }

  // Take ownership immediately so it is automatically freed on subsequent failures.
  std::unique_ptr<CPDF_PageObject> page_obj_holder(cpage_object);

  CPDF_Page* cpage = CPDFPageFromFPDFPage(page);
  if (!IsPageObject(cpage)) {
    return false;  // page_obj_holder automatically destroys cpage_object.
  }
  return cpage->InsertPageObjectAtIndex(index, std::move(page_obj_holder));
}
```
