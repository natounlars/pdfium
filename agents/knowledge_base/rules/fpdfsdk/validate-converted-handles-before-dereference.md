---
name: pdfium/fpdfsdk/validate-converted-handles-before-dereference
description: When converting public FPDF API handles or receiving nullable object pointers, verify non-null status before dereferencing, evaluating assertions, or passing to helper predicates.
rubric: correctness
severity: blocking
---

**Rule.** When converting public FPDF API handles to internal objects (such as
via CFXDIBitmapFromFPDFBitmap(), CPDFPageFromFPDFPage(), or
CPDFPageObjectFromFPDFPageObject()) or receiving nullable object pointers, check
that the converted pointer is non-null before dereferencing it, passing it into
helper functions or predicates (e.g. via an early return or !ptr ||
!Predicate(ptr)), wrapping it in smart pointers, or evaluating assertions on its
members.

**Why.** Public C API handles passed by external callers may be null or invalid,
and handle conversion helpers return nullptr on invalid inputs. Evaluating
assertions, passing unvalidated pointers into helper functions that dereference
them, or dereferencing converted handles directly causes a null pointer
dereference crash.

## Examples

Bad:

```cpp
// Direct assertion or smart pointer constructor without checking
RetainPtr<CFX_DIBitmap> holder(CFXDIBitmapFromFPDFBitmap(bitmap));
CHECK(!holder->IsPremultiplied());

// Passing unvalidated handle conversion result to helper function
CPDF_PageObject* pPageObj = CPDFPageObjectFromFPDFPageObject(page_object);
if (!PageObjectContainsMark(pPageObj, mark)) {
  return {nullptr, nullptr};
}
```

Good:

```cpp
// Validate conversion result before constructing smart pointer and asserting
CFX_DIBitmap* cbitmap = CFXDIBitmapFromFPDFBitmap(bitmap);
if (!cbitmap) {
  return;
}
RetainPtr<CFX_DIBitmap> holder(cbitmap);
CHECK(!holder->IsPremultiplied());

// Guard helper call with null check
CPDF_PageObject* pPageObj = CPDFPageObjectFromFPDFPageObject(page_object);
if (!pPageObj || !PageObjectContainsMark(pPageObj, mark)) {
  return {nullptr, nullptr};
}
```
