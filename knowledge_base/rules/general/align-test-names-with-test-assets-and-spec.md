---
name: pdfium/align-test-names-with-test-assets-and-spec
description: When naming test cases that load test asset files or exercise specification features, align test names with asset filenames and standard specification terminology
rubric: readability
severity: nit
---

**Rule.** When naming test cases (such as in `TEST`, `TEST_F`, or `TEST_P`) that
load specific test asset files or test standard PDF features, align the test
case name with the asset filename (e.g. `version_in_catalog.pdf` ->
`DocumentVersionInCatalog`) or standard PDF specification terminology rather
than internal engine method or class names (such as `GetRoot()`).

**Why.** Aligning test case names with their loaded test asset files and
standard specification terminology makes tests predictable and searchable,
clearly communicates the scenario under test, and avoids coupling test names to
transient internal method or class names.

## Examples

Bad:

```cpp
// Bad: Test named after internal method GetRoot() rather than asset filename.
TEST_F(FPDFViewEmbedderTest, DocumentVersionInRoot) {
  ASSERT_TRUE(OpenDocument("version_in_catalog.pdf"));
  int version;
  EXPECT_TRUE(FPDF_GetFileVersion(document(), &version));
  EXPECT_EQ(16, version);
}
```

Good:

```cpp
// Good: Test named after the loaded test asset and specification concept.
TEST_F(FPDFViewEmbedderTest, DocumentVersionInCatalog) {
  ASSERT_TRUE(OpenDocument("version_in_catalog.pdf"));
  int version;
  EXPECT_TRUE(FPDF_GetFileVersion(document(), &version));
  EXPECT_EQ(16, version);
}
```
