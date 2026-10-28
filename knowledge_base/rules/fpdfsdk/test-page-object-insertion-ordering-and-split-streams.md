---
name: pdfium/fpdfsdk/test-page-object-insertion-ordering-and-split-streams
description: When testing page object insertion or content stream regeneration, test intermediate insertion indices between existing objects and multi-stream documents
rubric: testing
severity: should_fix
---

**Rule.** When writing tests for page object insertion, ordering, or content
stream regeneration (such as with FPDFPage_InsertObjectAtIndex() or
FPDFPage_GenerateContent()), include test cases that insert objects at
intermediate indices between existing objects rather than testing only boundary
indices like 0. Additionally, verify object persistence and ordering on
documents with split or multiple /Contents streams (such as
hello_world_split_streams.pdf).

**Why.** Testing only boundary insertions on single-stream documents fails to
verify that intermediate z-ordering between existing page objects is preserved.
Furthermore, documents with multiple content streams require stream assignment
logic during regeneration that single-stream test fixtures do not exercise.

## Examples

Bad:

```cpp
// Only tests boundary index 0 on a single-stream document:
TEST_F(FPDFEditEmbedderTest, InsertObjectAtIndexZeroPersistsOrder) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedEmbedderTestPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  EXPECT_TRUE(FPDFPage_InsertObjectAtIndex(page.get(), red_rect, 0));
  EXPECT_TRUE(FPDFPage_GenerateContent(page.get()));
}
```

Good:

```cpp
// Tests intermediate insertion indices and split content streams:
TEST_F(FPDFEditEmbedderTest, InsertObjectAtIndexPersistsOrder) {
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedEmbedderTestPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  EXPECT_TRUE(FPDFPage_InsertObjectAtIndex(page.get(), red_rect, 0));
  EXPECT_TRUE(FPDFPage_InsertObjectAtIndex(page.get(), green_rect, 2));
}

TEST_F(FPDFEditEmbedderTest, InsertObjectAtIndexAcrossContentStreams) {
  ASSERT_TRUE(OpenDocument("hello_world_split_streams.pdf"));
  ScopedEmbedderTestPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  EXPECT_TRUE(FPDFPage_InsertObjectAtIndex(page.get(), red_rect, 0));
  EXPECT_TRUE(FPDFPage_InsertObjectAtIndex(page.get(), green_rect, 3));
  EXPECT_TRUE(FPDFPage_GenerateContent(page.get()));
}
```
