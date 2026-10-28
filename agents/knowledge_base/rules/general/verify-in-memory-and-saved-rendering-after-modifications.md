---
name: pdfium/verify-in-memory-and-saved-rendering-after-modifications
description: When modifying and saving PDF pages in embedder tests, verify rendering of both the in-memory page before saving and the reloaded saved document
rubric: testing
severity: should_fix
---

**Rule.** In embedder tests that modify a PDF document or page and save the
result, verify visual rendering of both the in-memory page immediately after
applying modifications (e.g. using RenderLoadedPage() and
CompareBitmapWithExpectationSuffix()) and the reloaded document after saving
(e.g. via VerifySavedDocumentWithExpectationSuffix() or VerifySavedRendering()).
Do not verify only the saved document or only the live in-memory page.

**Why.** Testing both the in-memory modified page and the saved document
verifies that modifications render correctly in the live document object model
and that serialization and reloading faithfully preserve the rendering output.

## Examples

Bad:

```cpp
ASSERT_NO_FATAL_FAILURE(InsertNewTextObject(page.get()));

EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
// Verifies only the saved document, omitting live in-memory rendering check.
VerifySavedDocumentWithExpectationSuffix(kSaveNewTextFilename);
```

Good:

```cpp
ASSERT_NO_FATAL_FAILURE(InsertNewTextObject(page.get()));

// Verify live in-memory rendering before saving.
ScopedFPDFBitmap bitmap = RenderLoadedPage(page.get());
CompareBitmapWithExpectationSuffix(bitmap.get(), kSaveNewTextFilename);

// Verify serialization round-trip after saving.
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
VerifySavedDocumentWithExpectationSuffix(kSaveNewTextFilename);
```
