---
name: pdfium/document-regression-test-intent
description: When writing regression or edge-case tests with non-obvious failure modes (such as avoiding hangs or crashes), add an explanatory comment documenting the guarded invariant.
rubric: readability
severity: nit
---

**Rule.** When adding or modifying regression test cases or edge-case tests
where the pass condition relies on successful execution rather than explicit
output value assertions (such as verifying that malformed or pathological inputs
do not crash, hang, or enter infinite loops), include an explanatory comment
preceding or within the test function. Document the specific bug condition,
invariant, or failure mode being guarded against.

**Why.** Regression tests that guard against crashes, hangs, or infinite loops
often lack explicit assertion macros beyond opening a document or loading a
page. An explanatory comment clarifies the test's purpose and prevents future
maintainers from inadvertently removing or misinterpreting seemingly trivial
test cases.

## Examples

Bad:

```cpp
TEST_F(FPDFRenderPatternEmbedderTest, ZeroTilingPatternStep509964646) {
  ASSERT_TRUE(OpenDocument("bug_509964646.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  ScopedFPDFBitmap bitmap = RenderLoadedPage(page.get());
  ASSERT_TRUE(bitmap);
}
```

Good:

```cpp
TEST_F(FPDFRenderPatternEmbedderTest, ZeroTilingPatternStep509964646) {
  // Rendering a tiling pattern with a zero step should not hang.
  ASSERT_TRUE(OpenDocument("bug_509964646.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  ScopedFPDFBitmap bitmap = RenderLoadedPage(page.get());
  ASSERT_TRUE(bitmap);
}
```
