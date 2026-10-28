---
name: pdfium/prefer-expect-gt-over-inverted-expect-lt
description: When asserting that a test value exceeds a baseline threshold in GoogleTest, use EXPECT_GT(actual, baseline) rather than inverting operands with EXPECT_LT(baseline, actual)
rubric: readability
severity: nit
---

**Rule.** In GoogleTest assertions (such as `EXPECT_GT`, `EXPECT_GE`,
`ASSERT_GT`, `ASSERT_GE`), place the expression or variable under test as the
first argument and the baseline or threshold as the second argument (e.g.,
`EXPECT_GT(actual, baseline)`). Do not invert the comparison by placing the
baseline first with a complementary operator (such as `EXPECT_LT(baseline,
actual)`).

**Why.** Placing the tested expression first aligns with standard
subject-predicate reading order and ensures GoogleTest failure messages clearly
report the tested value against the expected threshold instead of reporting the
baseline as the subject.

## Examples

Bad:

```cpp
// Inverted operand order obscures the tested expression and confuses failure logs:
EXPECT_LT(original_size, GetString().size());
EXPECT_LE(kMinExpectedSize, result.size());
```

Good:

```cpp
// Tested expression is first, matching natural reading order and clear diagnostics:
EXPECT_GT(GetString().size(), original_size);
EXPECT_GE(result.size(), kMinExpectedSize);
```
