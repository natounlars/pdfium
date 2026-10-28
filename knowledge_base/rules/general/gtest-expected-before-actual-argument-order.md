---
name: pdfium/gtest-expected-before-actual-argument-order
description: In GoogleTest assertions and test verification helpers, pass arguments and parameters in (expected, actual) order and explicitly name helper parameters expected and actual
rubric: readability
severity: should_fix
---

**Rule.** In GoogleTest equality and relational assertions (`EXPECT_EQ`,
`ASSERT_EQ`, `EXPECT_NE`, `ASSERT_NE`, `EXPECT_FLOAT_EQ`, `EXPECT_DOUBLE_EQ`,
`EXPECT_NEAR`, `EXPECT_LT`, `EXPECT_LE`, `EXPECT_GT`, `EXPECT_GE`,
`EXPECT_STREQ`, and their `ASSERT_*` counterparts), pass arguments in
`(expected, actual)` order, placing the baseline reference value first and the
tested expression second. Additionally, in custom test verification and
assertion helper functions that compare values, order parameters with expected
before actual (`(expected, actual)`) and explicitly name or prefix parameters
`expected` and `actual` rather than using ambiguous names like `matrix` or
`result`.

**Why.** GoogleTest failure messages explicitly label the first argument as
'Expected' and the second as 'Actual'. Reversing assertion arguments produces
inverted failure diagnostics that misattribute expected and actual values. In
test helper functions, generic or reversed parameter names create ambiguity at
call sites, leading to argument transposition and inverted assertion
diagnostics.

## Examples

Bad:

```cpp
// Bad: actual precedes expected in assertion macros.
EXPECT_EQ(word.word(), 'h');
EXPECT_EQ(word.CaretX(), expected_caret_x);

// Bad: generic parameter names create ambiguity and actual precedes expected.
void VerifyMatrix(const CFX_Matrix& matrix, CFX_Matrix result) {
  EXPECT_FLOAT_EQ(matrix.a, result.a);
  EXPECT_FLOAT_EQ(matrix.b, result.b);
}

void VerifyFloatRectExact(const CFX_FloatRect& rect,
                          float left, float bottom, float right, float top) {
  EXPECT_FLOAT_EQ(rect.left, left);
}
```

Good:

```cpp
// Good: expected reference value precedes actual computed value.
EXPECT_EQ('h', word.word());
EXPECT_EQ(expected_caret_x, word.CaretX());

// Good: helper parameters ordered and named as (expected, actual).
void VerifyMatrixExact(const CFX_Matrix& expected, const CFX_Matrix& actual) {
  EXPECT_FLOAT_EQ(expected.a, actual.a);
  EXPECT_FLOAT_EQ(expected.b, actual.b);
}

void VerifyFloatRectExact(float left, float bottom, float right, float top,
                          const CFX_FloatRect& rect) {
  EXPECT_FLOAT_EQ(left, rect.left);
}
```
