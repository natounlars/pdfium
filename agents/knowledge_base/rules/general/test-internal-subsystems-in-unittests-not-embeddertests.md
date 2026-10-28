---
name: pdfium/test-internal-subsystems-in-unittests-not-embeddertests
description: When writing tests or configuring build targets, test internal classes directly in *_unittest.cpp without public dependencies, and test public FPDF APIs in *_embeddertest.cpp
rubric: design
severity: should_fix
---

**Rule.** Maintain strict separation between unit tests (`*_unittest.cpp` in
`pdfium_unittests`) and embedder tests (`*_embeddertest.cpp` in
`pdfium_embeddertests`):

1. **Internal Subsystem Testing**: Test internal PDFium classes (such as `CPDF_*`, `CFX_*`, or `CXFA_*`) directly in unit tests (`*_unittest.cpp`). Do not add `:pdfium_public_headers` to `pdfium_unittest_deps` or call public C APIs (`FPDF_*`) from unit tests. Conversely, do not use embedder tests to inspect or verify private internal subsystem structures via conversion helpers (such as `CPDFPageFromFPDFPage()`).
2. **Public API Testing**: Test public C APIs (`FPDF_*`) in embedder tests (`*_embeddertest.cpp` depending on `pdfium_embeddertest_deps`), not in separate unit test suites. When testing public API error handling or corrupted document states, expose explicit `*ForTesting` helper methods on underlying core classes (such as `CPDF_Document::SetRootForTesting()`) and call them in embedder tests using conversion helpers like `CPDFDocumentFromFPDFDocument()`.

**Why.** Unit tests and embedder tests serve distinct architectural tiers. Unit
tests provide fast, isolated verification of internal class contracts and
implementation logic without depending on public API headers. Embedder tests
validate public C APIs as consumed by external embedders within full document
lifecycles. Bypassing public APIs in embedder tests couples integration tests to
private implementation details, while calling public APIs or adding public
headers in unit tests violates layering and fragments test suites.

## Examples

Bad:

```cpp
// Bad: Adding public headers to unit test deps or calling FPDF_* in unittests
// In BUILD.gn:
group("pdfium_unittest_deps") {
  public_deps = [
    ":pdfium_public_headers",
    "core/fxcrt",
  ]
}

// In core/fpdfapi/page/cpdf_page_unittest.cpp:
#include "public/fpdfview.h"
TEST(CPDF_PageTest, LoadPage) {
  FPDF_DOCUMENT doc = FPDF_LoadDocument(...);
}

// Bad: Inspecting internal subsystem objects in embedder tests
// In fpdfsdk/fpdf_view_embeddertest.cpp:
TEST_F(FPDFViewEmbedderTest, RenderCache) {
  ASSERT_TRUE(OpenDocument("test.pdf"));
  FPDF_PAGE page = LoadPage(0);
  CPDF_Page* cpage = CPDFPageFromFPDFPage(page);
  EXPECT_TRUE(cpage->GetPageImageCache());
  UnloadPage(page);
}

// Bad: Creating unit tests for public SDK APIs using ad-hoc mock documents
// In fpdfsdk/fpdf_catalog_unittest.cpp:
TEST_F(PDFCatalogTest, SetLanguage) {
  auto* doc = static_cast<CPDF_TestDocument*>(
      CPDFDocumentFromFPDFDocument(m_pDoc.get()));
  doc->SetRoot(nullptr);
  EXPECT_FALSE(FPDFCatalog_SetLanguage(m_pDoc.get(), "en-US"));
}
```

Good:

```cpp
// Good: Unit tests exercise internal classes directly without public headers
// In BUILD.gn:
group("pdfium_unittest_deps") {
  public_deps = [
    "core/fxcrt",
    "testing:unit_test_support",
  ]
}

// In core/fpdfapi/page/cpdf_pageimagecache_unittest.cpp:
TEST(CPDFPageImageCache, CacheLogic) {
  auto doc = std::make_unique<CPDF_TestDocument>();
  auto page = pdfium::MakeRetain<CPDF_Page>(doc.get(), ...);
  EXPECT_TRUE(page->GetPageImageCache());
}

// Good: Embedder tests test public APIs, using *ForTesting helpers for edge cases
// In fpdfsdk/fpdf_catalog_embeddertest.cpp:
TEST_F(FPDFCatalogTest, SetLanguageInvalidDocument) {
  ScopedFPDFDocument doc(FPDF_CreateNewDocument());
  CPDFDocumentFromFPDFDocument(doc.get())->SetRootForTesting(nullptr);
  EXPECT_FALSE(FPDFCatalog_SetLanguage(doc.get(), "en-US"));
}
```
