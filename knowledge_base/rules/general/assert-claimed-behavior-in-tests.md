---
name: pdfium/assert-claimed-behavior-in-tests
description: When writing unit or embedder tests, include explicit assertions verifying claimed behaviors instead of leaving empty comment stubs or setup-only bodies
rubric: testing
severity: should_fix
---

**Rule.** In unit and embedder tests (`TEST`, `TEST_F`, `TEST_P`), ensure every
test case executes logic and includes explicit assertions (`EXPECT_*` or
`ASSERT_*`) directly verifying the specific behaviors, return values, call
counts, or invariants stated in test names or comments. Avoid empty test stubs
containing only comments or TODOs, as well as test cases that merely perform
fixture setup or document loading without asserting the expected outcome; either
implement executable verification or remove unused stubs.

**Why.** Test cases that are empty stubs or that perform setup without asserting
expected outcomes pass trivially without verifying behavior. This creates a
false sense of test coverage and leaves claimed features or bug fixes untested.

## Examples

Bad:

```cpp
// Bad: Empty stub with only comments describing intended behavior.
TEST(FPDFSysFontInfoTest, Version1Versus2Comparison) {
  // Version 1: Calls EnumFonts upfront, builds font list, then calls MapFont.
  // Version 2: Skips EnumFonts, calls MapFont directly per-request.
}

// Bad: Performs document/fixture setup but does not assert claimed behavior.
TEST_F(FPDFPerRequestFontMatchingTest, PerRequestFontMatching) {
  // Verify version 2 works: skips EnumFonts, uses MapFont per-request.
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
}
```

Good:

```cpp
// Good: Executes logic and explicitly asserts the claimed behavior and call counts.
TEST_F(FPDFSysFontInfoTest, Version2SkipsEnumFonts) {
  SetupVersion(2);
  ASSERT_TRUE(OpenDocument("hello_world.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  ScopedFPDFBitmap bitmap = RenderPage(page.get());
  ASSERT_TRUE(bitmap);
  UnloadPage(page);

  // Version 2 should NOT call EnumFonts but should call MapFont.
  EXPECT_EQ(enum_fonts_call_count_, 0);
  EXPECT_GT(map_font_call_count_, 0);
}
```
