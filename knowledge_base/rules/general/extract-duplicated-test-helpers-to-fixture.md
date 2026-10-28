---
name: pdfium/extract-duplicated-test-helpers-to-fixture
description: When helper lambdas or utility routines are duplicated across multiple test cases, extract the shared logic into test fixture methods or file-local helpers
rubric: design
severity: nit
---

**Rule.** Extract helper lambdas or utility functions shared across multiple
test cases into member methods on the test fixture class or into an anonymous
namespace helper. Do not duplicate identical or near-identical helper lambdas
inside multiple TEST(), TEST_F(), or TEST_P() bodies.

**Why.** Duplicating helper lambdas across individual test cases introduces
boilerplate and maintenance overhead. Centralizing shared logic in the test
fixture class or file-local helpers keeps test bodies focused on
scenario-specific behavior and ensures updates to test utilities are made in a
single place.

## Examples

Bad:

```cpp
TEST_F(FPDFPPOEmbedderTest, PageOperationA) {
  auto GetPageChecksum = [](FPDF_DOCUMENT doc, int index) -> std::string {
    ScopedFPDFPage page(FPDF_LoadPage(doc, index));
    auto bitmap = RenderPage(page.get());
    return HashBitmap(bitmap.get());
  };
  EXPECT_EQ(GetPageChecksum(document(), 0), kExpectedChecksumA);
}

TEST_F(FPDFPPOEmbedderTest, PageOperationB) {
  auto GetPageChecksum = [](FPDF_DOCUMENT doc, int index) -> std::string {
    ScopedFPDFPage page(FPDF_LoadPage(doc, index));
    auto bitmap = RenderPage(page.get());
    return HashBitmap(bitmap.get());
  };
  EXPECT_EQ(GetPageChecksum(document(), 1), kExpectedChecksumB);
}
```

Good:

```cpp
class FPDFPPOEmbedderTest : public EmbedderTest {
 public:
  std::string GetPageChecksum(FPDF_DOCUMENT doc, int index) {
    ScopedFPDFPage page(FPDF_LoadPage(doc, index));
    auto bitmap = RenderPage(page.get());
    return HashBitmap(bitmap.get());
  }
};

TEST_F(FPDFPPOEmbedderTest, PageOperationA) {
  EXPECT_EQ(GetPageChecksum(document(), 0), kExpectedChecksumA);
}

TEST_F(FPDFPPOEmbedderTest, PageOperationB) {
  EXPECT_EQ(GetPageChecksum(document(), 1), kExpectedChecksumB);
}
```
