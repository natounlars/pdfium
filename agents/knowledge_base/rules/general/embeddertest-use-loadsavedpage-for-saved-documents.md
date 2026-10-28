---
name: pdfium/embeddertest-use-loadsavedpage-for-saved-documents
description: In EmbedderTest tests, use fixture saved-document helpers (FPDF_SaveAsCopy, OpenScopedSavedDocument, LoadScopedSavedPage, VerifySavedDocument) instead of custom writers, LoadPage, or manual verification boilerplate
rubric: readability
severity: should_fix
---

**Rule.** In EmbedderTest test cases, use the fixture's built-in FPDF_FILEWRITE
implementation (FPDF_SaveAsCopy(document(), this, ...)) and scoped helper
methods (OpenScopedSavedDocument(), LoadScopedSavedPage()) to save, reload, and
inspect documents instead of creating custom FPDF_FILEWRITE buffers, manual
FPDF_LoadMemDocument() calls, or explicit OpenSavedDocument() / CloseSavedPage()
calls. When verifying page 0 rendering against expectations, use
VerifySavedDocument() or VerifySavedDocumentWithExpectationSuffix() directly
rather than manually loading the page and calling VerifySavedRendering(). Never
call LoadPage() on saved documents, as it operates on the pre-save document.

**Why.** EmbedderTest provides built-in FPDF_FILEWRITE stream management, RAII
scoped wrappers (ScopedSavedDoc, ScopedSavedPage), and one-step verification
helpers (VerifySavedDocument) that eliminate boilerplate and prevent resource
leaks. Using LoadPage() operates on the pre-save document() fixture rather than
saved_document(), causing assertions to evaluate the unmodified document instead
of validating saved changes.

## Examples

Bad:

```cpp
// Custom buffer writing or calling LoadPage:
ASSERT_TRUE(FPDF_SaveAsCopy(document(), &custom_writer, 0));
FPDF_PAGE bad_page = LoadPage(0);  // Evaluates pre-save document!

// Redundant boilerplate for single-page saved rendering verification:
ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
ASSERT_TRUE(saved_doc);
ScopedSavedPage saved_page = LoadScopedSavedPage(0);
ASSERT_TRUE(saved_page);
VerifySavedRenderingWithExpectationSuffix(saved_page.get(), kExpectedPng);
```

Good:

```cpp
// Built-in writer with RAII scoped helpers for multi-page inspection:
ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
ASSERT_TRUE(saved_doc);
ScopedSavedPage saved_page = LoadScopedSavedPage(0);

// Direct single-step verification for page 0 rendering expectations:
VerifySavedDocumentWithExpectationSuffix(kExpectedPng);
```
