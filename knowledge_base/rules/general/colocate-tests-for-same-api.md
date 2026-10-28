---
name: pdfium/colocate-tests-for-same-api
description: When adding test cases for an API or class, colocate them in the existing test file and fixture, and group related cases contiguously without interleaving
rubric: design
severity: should_fix
---

**Rule.** When writing new test cases for an API, class, or feature, colocate
them in the test file and test fixture where existing tests for that API or
component reside rather than creating duplicate test files or fixtures.
Additionally, within a test file, group related test cases for the same target
class or feature contiguously (e.g., in a dedicated section or at the end of the
file) rather than interleaving them with tests for other components.

**Why.** Colocating and grouping tests by target API and component ensures test
coverage is easy to find, audit, and maintain. Scattering tests across multiple
files or interleaving test cases for distinct classes disrupts the logical
organization of the test suite and complicates test discovery and navigation.

## Examples

Bad:

```cpp
// 1. Scattering tests for an existing API across separate test files:
// In fpdfsdk/fpdf_editimg_embeddertest.cpp
TEST_F(PDFEditImgTest, GetRotatedRenderedBitmap) {
  // Testing FPDFImageObj_GetRenderedBitmap() in a separate image test file
  // when existing tests for FPDFImageObj_* live in fpdf_edit_embeddertest.cpp.
  ScopedFPDFBitmap bitmap(
      FPDFImageObj_GetRenderedBitmap(doc.get(), page.get(), image_obj));
  EXPECT_TRUE(bitmap);
}

// 2. Interleaving test cases for distinct classes within the same file:
// In core/fxcrt/bidi_unittest.cpp
TEST(fxcrt, BidiStringRightLeftWeakLeftRight) {
  // Tests CFX_BidiString
}

TEST(fxcrt, BidiResolverEmpty) {
  CFX_BidiResolver resolver(WideString(),
                            CFX_BidiResolver::BaseDirection::kAuto);
}

TEST(fxcrt, BidiStringSetDirectionLeft) {
  // Tests CFX_BidiString
}
```

Good:

```cpp
// 1. Colocate tests in the existing test file and fixture for that API:
// In fpdfsdk/fpdf_edit_embeddertest.cpp
TEST_F(FPDFEditEmbedderTest, GetRenderedBitmapForRotatedImage) {
  ScopedFPDFBitmap bitmap(
      FPDFImageObj_GetRenderedBitmap(doc.get(), page.get(), image_obj));
  EXPECT_TRUE(bitmap);
}

// 2. Group test cases by target class/feature contiguously:
// In core/fxcrt/bidi_unittest.cpp
TEST(fxcrt, BidiStringRightLeftWeakLeftRight) {
  // Tests CFX_BidiString
}

TEST(fxcrt, BidiStringSetDirectionLeft) {
  // Tests CFX_BidiString
}

// Group tests for CFX_BidiResolver together
TEST(fxcrt, BidiResolverEmpty) {
  CFX_BidiResolver resolver(WideString(),
                            CFX_BidiResolver::BaseDirection::kAuto);
}
```
