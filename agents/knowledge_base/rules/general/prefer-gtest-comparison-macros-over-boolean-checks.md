---
name: pdfium/prefer-gtest-comparison-macros-over-boolean-checks
description: In GoogleTest assertions, use specific comparison macros like EXPECT_EQ or EXPECT_NE instead of wrapping equality or relational comparisons in EXPECT_TRUE or EXPECT_FALSE
rubric: readability
severity: should_fix
---

**Rule.** In GoogleTest assertions, use direct comparison macros such as
EXPECT_EQ(a, b), EXPECT_NE(a, b), EXPECT_LT, EXPECT_LE, EXPECT_GT, or EXPECT_GE
(and their ASSERT_* counterparts) instead of wrapping comparisons inside
EXPECT_TRUE(a == b) or EXPECT_FALSE(a == b).

**Why.** Direct comparison assertion macros like EXPECT_EQ and EXPECT_NE print
both operands' evaluated values when an assertion fails. Wrapping comparison
expressions in EXPECT_TRUE or EXPECT_FALSE produces generic boolean failure
messages without revealing what values caused the failure.

## Examples

Bad:

```cpp
// Uninformative failure message
EXPECT_FALSE(r == 0);
EXPECT_TRUE(count == expected_count);
```

Good:

```cpp
// Informative failure message printing actual vs expected values
EXPECT_NE(0u, r);
EXPECT_EQ(expected_count, count);
```
