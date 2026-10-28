---
name: pdfium/fpdfsdk/validate-matching-documents-for-public-handles
description: When public embedder API functions accept multiple object handles, validate that all objects belong to the same document before performing cross-object operations
rubric: safety
severity: should_fix
---

**Rule.** In public embedder API functions (`fpdfsdk/`) that take multiple
object handles (such as a page and a page object, or a document and a page
object), validate that the underlying objects belong to the same document before
performing operations across them. Return an error indicator (such as `false` or
`nullptr`) if the documents do not match or are null.

**Why.** Callers of public embedder APIs can mistakenly pass handles originating
from different documents. Operating on resources across mismatched documents can
cause invalid resource lookups, memory corruption, or crashes.

## Examples

Bad:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetImageMetadata(FPDF_PAGEOBJECT image_object,
                              FPDF_PAGE page,
                              FPDF_IMAGE_METADATA* metadata) {
  auto* pImg = CPDFImageObjectFromFPDFPageObject(image_object);
  CPDF_Page* pPage = CPDFPageFromFPDFPage(page);
  if (!pImg || !pPage || !pPage->GetDocument() || !pImg->GetStream()) {
    return false;
  }
  // Mismatched documents between page and image object are unchecked.
  RetainPtr<CPDF_DIB> pSource = pImg->CreateNewDIB();
  return PopulateMetadata(pImg, pPage, metadata);
}
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetImageMetadata(FPDF_PAGEOBJECT image_object,
                              FPDF_PAGE page,
                              FPDF_IMAGE_METADATA* metadata) {
  auto* pImg = CPDFImageObjectFromFPDFPageObject(image_object);
  CPDF_Page* pPage = CPDFPageFromFPDFPage(page);
  if (!pImg || !pPage || !pPage->GetDocument() || !pImg->GetStream()) {
    return false;
  }
  if (pPage->GetDocument() != pImg->GetDocument()) {
    return false;
  }
  RetainPtr<CPDF_DIB> pSource = pImg->CreateNewDIB();
  return PopulateMetadata(pImg, pPage, metadata);
}
```
