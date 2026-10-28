---
name: pdfium/use-scoped-fpdf-wrappers
description: When managing FPDF C API handles, loading embedder test pages/documents, or removing page objects, use ScopedFPDF* RAII wrappers or LoadScopedPage() instead of manual cleanup
rubric: design
severity: blocking
---

**Rule.** When acquiring or managing PDFium public C API handles (such as
`FPDF_DOCUMENT`, `FPDF_PAGE`, `FPDF_BITMAP`, `FPDF_PAGEOBJECT`, `FPDF_TEXTPAGE`,
`FPDF_ANNOTATION`, or `FPDF_AVAIL`) in C++ code (including embedder tests, unit
tests, fuzzers, and helper tools), wrap them in `ScopedFPDF*` RAII types from
`public/cpp/fpdf_scopers.h` (e.g., `ScopedFPDFPage`, `ScopedFPDFDocument`,
`ScopedFPDFBitmap`, `ScopedFPDFPageObject`) instead of invoking manual cleanup
functions like `FPDF_ClosePage()`, `FPDF_CloseDocument()`,
`FPDFPageObj_Destroy()`, or `FPDFBitmap_Destroy()`.

In `EmbedderTest` test cases, use RAII fixture helpers such as `LoadScopedPage()` (returning `ScopedPage` / `ScopedEmbedderTestPage`), `OpenScopedSavedDocument()` (`ScopedSavedDoc`), and `LoadScopedSavedPage()` (`ScopedSavedPage`) instead of manual `FPDF_LoadPage()`/`FPDF_ClosePage()`, `LoadPage()`/`UnloadPage()`, `OpenSavedDocument()`/`CloseSavedDocument()`, or `LoadSavedPage()`/`CloseSavedPage()`.

Additionally, when removing objects from a page or form via `FPDFPage_RemoveObject()` or `FPDFFormObj_RemoveObject()`, ownership transfers to the caller; wrap the removed object in a `ScopedFPDFPageObject` (or explicitly destroy it) to prevent memory leaks.

**Why.** Manual cleanup functions are error-prone and easily bypassed when
assertions fail (`ASSERT_*`) or functions return early, leaking resources across
test runs. RAII wrappers (`ScopedFPDF*`, `ScopedPage`, `ScopedSavedDoc`) ensure
automatic, deterministic cleanup on all scope exits. In embedder tests,
`LoadScopedPage()` also ensures form event cleanup (such as
`FORM_OnBeforeClosePage`) is properly triggered. Furthermore, functions like
`FPDFPage_RemoveObject()` transfer ownership to the caller, requiring explicit
scoped management.

## Examples

Bad:

```cpp
// Bad: Manual C API cleanup and manual page/saved document loading
FPDF_PAGE page = FPDF_LoadPage(document(), 0);
ASSERT_TRUE(page);
FPDF_ClosePage(page);

// Bad: Removing an object transfers ownership without scoping, leaking memory
FPDF_PAGEOBJECT object = FPDFPage_GetObject(page, 0);
ASSERT_TRUE(FPDFPage_RemoveObject(page, object));

// Bad: Manual fixture load/unload and saved document management
FPDF_PAGE test_page = LoadPage(0);
ASSERT_TRUE(test_page);
UnloadPage(test_page);

OpenSavedDocument();
FPDF_PAGE saved_page = LoadSavedPage(0);
ASSERT_TRUE(saved_page);
CloseSavedPage(saved_page);
CloseSavedDocument();
```

Good:

```cpp
// Good: ScopedEmbedderTestPage / LoadScopedPage handles lifetime automatically
ScopedPage page = LoadScopedPage(0);
ASSERT_TRUE(page);

// Good: Wrap removed object in ScopedFPDFPageObject to manage transferred ownership
ScopedFPDFPageObject object(FPDFPage_GetObject(page.get(), 0));
ASSERT_TRUE(object);
ASSERT_TRUE(FPDFPage_RemoveObject(page.get(), object.get()));

// Good: RAII helpers for saved documents and pages
ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
ASSERT_TRUE(saved_doc);
ScopedSavedPage saved_page = LoadScopedSavedPage(0);
ASSERT_TRUE(saved_page);
```
