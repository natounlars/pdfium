---
name: pdfium/prefer-loading-pdf-fixtures-in-embedder-tests
description: When writing embedder tests that inspect or modify documents, prefer loading existing PDF fixtures with OpenDocument() over assembling documents programmatically from scratch
rubric: readability
severity: should_fix
---

**Rule.** In embedder tests, prefer loading existing test PDF documents with
OpenDocument() rather than constructing documents, pages, and objects
programmatically from scratch, unless the test specifically exercises
document-creation APIs.

**Why.** Programmatically assembling PDF documents, pages, and image objects in
embedder test bodies adds significant boilerplate, increases maintenance
overhead, and tests synthetic objects rather than realistic PDF structures
produced by standard generators.

## Examples

Bad:

```cpp
ScopedFPDFDocument doc(FPDF_CreateNewDocument());
ScopedFPDFPage page(FPDFPage_New(doc.get(), 0, 256, 256));
ScopedFPDFBitmap bitmap(FPDFBitmap_Create(256, 256, 0));
// ... fill bitmap, create image object, insert into page, generate content ...
```

Good:

```cpp
ASSERT_TRUE(OpenDocument("embedded_images.pdf"));
FPDF_PAGE page = LoadPage(0);
ASSERT_TRUE(page);
FPDF_PAGEOBJECT obj = FPDFPage_GetObject(page, 38);
ASSERT_EQ(FPDF_PAGEOBJ_IMAGE, FPDFPageObj_GetType(obj));
```
