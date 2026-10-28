---
name: pdfium/prefer-parameterized-tests-over-test-body-helpers
description: When varying test parameters across cases, avoid delegating test bodies to helper functions called by thin TEST_F cases; use TEST_P parameterized tests instead
rubric: readability
severity: should_fix
---

**Rule.** Avoid wrapping entire unit test bodies into helper functions called by
multiple thin `TEST_F` test cases. When testing multiple parameter combinations
or configurations, use GoogleTest value-parameterized tests (`TEST_P`,
`INSTANTIATE_TEST_SUITE_P`, and `testing::WithParamInterface<T>`) or inline the
test logic directly.

**Why.** Delegating test setup, execution, and assertions to a shared helper
function called by one-line `TEST_F` cases obscures test structure and makes
assertion failures harder to trace to specific parameters. Value-parameterized
tests (`TEST_P`) explicitly bind and report test parameters and integrate
natively with GoogleTest runner reporting.

## Examples

Bad:

```cpp
void TestTextLayout(TextContent content,
                    CFX_BidiResolver::ParagraphDirection direction) {
  // Test setup, execution, and assertions...
}

TEST_F(CPVT_SectionTest, OutputLines_EnglishAndHebrew_AutoDirection) {
  TestTextLayout(TextContent::kEnglishAndHebrew,
                 CFX_BidiResolver::ParagraphDirection::kAuto);
}

TEST_F(CPVT_SectionTest, OutputLines_EnglishAndHebrew_LtrDirection) {
  TestTextLayout(TextContent::kEnglishAndHebrew,
                 CFX_BidiResolver::ParagraphDirection::kLeftToRight);
}
```

Good:

```cpp
class CPVT_SectionLayoutTest
    : public CPVT_SectionTest,
      public testing::WithParamInterface<LayoutTestData> {};

TEST_P(CPVT_SectionLayoutTest, OutputLines) {
  const LayoutTestData& test_data = GetParam();
  // Test setup, execution, and assertions parameterized by test_data...
}

INSTANTIATE_TEST_SUITE_P(CPVT_SectionLayoutTest,
                         CPVT_SectionLayoutTest,
                         testing::ValuesIn(kLayoutTestData));
```
