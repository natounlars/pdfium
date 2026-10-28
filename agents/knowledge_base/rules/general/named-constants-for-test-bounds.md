---
name: pdfium/named-constants-for-test-bounds
description: When checking boundary thresholds in tests, define named static constexpr constants and use inclusive comparisons like EXPECT_LE/EXPECT_GE rather than adjusted strict inequality magic numbers
rubric: readability
severity: nit
---

**Rule.** When testing boundary thresholds or size limits, define
self-documenting `static constexpr` constants in the local test scope rather
than inlining magic numbers. Use inclusive GoogleTest assertions (`EXPECT_LE`,
`EXPECT_GE`) with the exact expected boundary value instead of adjusting numeric
literals to use strict inequalities (`EXPECT_LT`, `EXPECT_GT`).

**Why.** Named `static constexpr` constants clarify the meaning of threshold
values for readers. Testing inclusive bounds against the exact threshold
prevents off-by-one errors and avoids artificial value adjustments (such as
subtracting or adding 1) to fit strict inequalities.

## Examples

Bad:

```cpp
// Magic number adjusted by 1 to satisfy strict inequality:
EXPECT_LT(1600u, original_size);
```

Good:

```cpp
static constexpr size_t kExpectedMinimumOriginalSize = 1601;
EXPECT_LE(kExpectedMinimumOriginalSize, original_size);
```
