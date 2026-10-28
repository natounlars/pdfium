---
name: pdfium/align-test-helper-params-with-test-names
description: When writing test helper functions for multi-case test suites, align helper parameter order with test name descriptor segments and prefer scoped enums over booleans
rubric: readability
severity: nit
---

**Rule.** Align the parameter ordering of test helper functions with the
sequence of descriptive components in test case names (e.g.,
Test_DimensionA_DimensionB calling Helper(DimensionA, DimensionB)). For
multi-state or multi-dimensional test configurations, pass explicit scoped enum
values instead of ambiguous boolean flags.

**Why.** Matching helper parameter ordering to test case naming structure and
using explicit enums makes test matrices predictable, prevents transposed
arguments, and clarifies tested permutations without inspecting helper
definitions.

## Examples

Bad:

```cpp
TEST_F(CPVT_SectionTest, OutputLines_EnglishAndHebrew_AutoDirection) {
  // Helper parameter order is inverted relative to test name, and uses raw bool.
  TestTextLayout(CFX_BidiResolver::ParagraphDirection::kAuto, true);
}
```

Good:

```cpp
TEST_F(CPVT_SectionTest, OutputLines_EnglishAndHebrew_AutoDirection) {
  // Helper parameter order matches test descriptor segments with explicit enums.
  TestTextLayout(TextContent::kEnglishAndHebrew,
                 CFX_BidiResolver::ParagraphDirection::kAuto);
}
```
