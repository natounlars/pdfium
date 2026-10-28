---
name: pdfium/use-unsigned-literals-in-gtest-assertions
description: In GoogleTest assertions comparing against unsigned expressions, use unsigned integer literal suffixes like 0u to match operand types and prevent sign-compare warnings
rubric: correctness
severity: blocking
---

**Rule.** In GoogleTest assertions (such as EXPECT_EQ, ASSERT_EQ, EXPECT_NE, and
ASSERT_NE), use unsigned integer literal suffixes (e.g., 0u, 1u) when comparing
against unsigned variables, return values, or expressions. Do not use unadorned
signed integer literals (e.g., 0) when comparing with unsigned values.

**Why.** GoogleTest comparison assertion macros compare operands directly;
passing a signed literal alongside an unsigned value causes signed/unsigned type
mismatches and compiler -Wsign-compare errors across CI bots.

## Examples

Bad:

```cpp
// Compilation error on try bots due to -Wsign-compare signed/unsigned mismatch.
uint32_t count = GetItemCount();
EXPECT_EQ(0, count);
ASSERT_NE(0, buffer.size());
```

Good:

```cpp
// Matching unsigned literal suffix prevents compiler warnings.
uint32_t count = GetItemCount();
EXPECT_EQ(0u, count);
ASSERT_NE(0u, buffer.size());
```
