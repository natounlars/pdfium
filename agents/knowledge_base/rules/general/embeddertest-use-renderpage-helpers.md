---
name: pdfium/embeddertest-use-renderpage-helpers
description: In EmbedderTest fixtures, use RenderPage, RenderLoadedPage, or RenderSavedPage helpers instead of open-coding manual bitmap allocation and page rendering boilerplate
rubric: readability
severity: nit
---

**Rule.** In EmbedderTest test fixtures and subclasses, use built-in rendering
helper methods such as RenderPage(), RenderPageWithFlags(), RenderLoadedPage(),
or RenderSavedPage() instead of manually querying page dimensions, creating and
filling bitmaps, and calling FPDF_RenderPageBitmap(). Reserve open-coded bitmap
rendering strictly for tests that explicitly validate custom render coordinates,
non-standard color schemes, or progressive rendering APIs.

**Why.** EmbedderTest provides standardized rendering helpers that encapsulate
querying page dimensions, handling page transparency and background fills, and
invoking FPDF_RenderPageBitmap() and FPDF_FFLDraw(). Using these helpers
eliminates repetitive rendering boilerplate, prevents subtle stride or alpha
setup discrepancies, and keeps test cases focused on the behavior under test.

## Examples

Bad:

```cpp
ScopedFPDFPage page(FPDF_LoadPage(document(), kInitialPageIndex));
ASSERT_TRUE(page);
int width = static_cast<int>(FPDF_GetPageWidth(page.get()));
int height = static_cast<int>(FPDF_GetPageHeight(page.get()));
ScopedFPDFBitmap bitmap(FPDFBitmap_Create(width, height, 0));
ASSERT_TRUE(FPDFBitmap_FillRect(bitmap.get(), 0, 0, width, height, 0xFFFFFFFF));
FPDF_RenderPageBitmap(bitmap.get(), page.get(), 0, 0, width, height, 0, 0);
```

Good:

```cpp
ScopedFPDFPage page(FPDF_LoadPage(document(), kInitialPageIndex));
ASSERT_TRUE(page);
ScopedFPDFBitmap bitmap = RenderPage(page.get());
ASSERT_TRUE(bitmap);
```
