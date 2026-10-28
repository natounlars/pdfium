---
name: pdfium/document-caller-takes-ownership-on-release
description: When adopting handles into smart pointers or releasing ownership via release() or Leak() across API boundaries, document the ownership transition adjacent to the call.
rubric: readability
severity: nit
---

**Rule.** In public C API wrappers and across API boundaries, explicitly
document memory ownership transitions with inline comments placed directly
adjacent to the transition point. When adopting raw C API handles into owning
smart pointers (such as std::unique_ptr), add a comment clarifying that PDFium
takes ownership from the embedder. When relinquishing ownership from a smart
pointer to the caller (e.g. via std::unique_ptr::release() or
RetainPtr::Leak()), place an explanatory comment (such as `// Caller takes
ownership.`) immediately adjacent to the .release() or .Leak() call rather than
at variable initialization or earlier in the function.

**Why.** Raw C API handle types and manual .release() / .Leak() calls cannot
express C++ ownership semantics in their type signatures and can resemble
accidental memory leaks. Documenting ownership transitions directly at the point
of transfer clarifies the API contract, explains why dropping or assuming RAII
tracking is safe, and prevents maintainers from misinterpreting intentional
transfers as bugs.

## Examples

Bad:

```cpp
// Bad: Adopting raw C API handles without documenting ownership takeover.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPage_InsertObjectAtIndex(FPDF_PAGE page,
                             FPDF_PAGEOBJECT page_object,
                             size_t index) {
  CPDF_PageObject* cpage_object =
      CPDFPageObjectFromFPDFPageObject(page_object);
  if (!cpage_object) {
    return false;
  }
  std::unique_ptr<CPDF_PageObject> page_obj_holder(cpage_object);
  ...
}

// Bad: Comment placed at initialization rather than directly adjacent to release().
// Caller takes ownership of the removed page object.
std::unique_ptr<CPDF_PageObject> removed_object =
    form_obj->form()->RemovePageObject(cpage_object);
if (!removed_object) {
  return false;
}
form_obj->SetDirty(true);
removed_object.release();
return true;
```

Good:

```cpp
// Good: Document ownership adoption directly at the smart pointer adoption point.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPage_InsertObjectAtIndex(FPDF_PAGE page,
                             FPDF_PAGEOBJECT page_object,
                             size_t index) {
  CPDF_PageObject* cpage_object =
      CPDFPageObjectFromFPDFPageObject(page_object);
  if (!cpage_object) {
    return false;
  }
  // Take ownership back from the embedder across the C API.
  std::unique_ptr<CPDF_PageObject> page_obj_holder(cpage_object);
  ...
}

// Good: Document caller ownership transfer directly adjacent to release() or Leak().
std::unique_ptr<CPDF_PageObject> removed_object =
    form_obj->form()->RemovePageObject(cpage_object);
if (!removed_object) {
  return false;
}
form_obj->SetDirty(true);

// Caller takes ownership of the removed page object.
removed_object.release();
return true;
```
