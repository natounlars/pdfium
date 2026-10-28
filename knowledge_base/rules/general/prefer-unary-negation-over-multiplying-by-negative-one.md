---
name: pdfium/prefer-unary-negation-over-multiplying-by-negative-one
description: When negating numbers, expressions, or CheckedNumeric/FX_SAFE_* values, use unary negation (-x) instead of multiplying or compound-multiplying by -1
rubric: readability
severity: should_fix
---

**Rule.** Use unary negation (`-x`) rather than multiplying or
compound-multiplying by negative one (`-1 * x`, `x * -1`, `x *= -1`, or `-1.0f *
x`) when inverting the sign of numeric variables, constants, expressions, or
checked arithmetic wrappers (`pdfium::CheckedNumeric`, `FX_SAFE_*`).

**Why.** Unary minus is the standard, idiomatic C++ syntax for negation, is
clearer to read, and avoids redundant arithmetic multiplication.
`pdfium::CheckedNumeric` and `FX_SAFE_*` typedefs implement unary `operator-()`,
which safely inverts the sign while preserving overflow tracking.

## Examples

Bad:

```cpp
// Redundant multiplication by -1 on scalar and matrix expressions:
static constexpr FS_MATRIX kBitmapMatrix{
    0, -1 * kScaleX * kBitmapWidth, kScaleY * kBitmapHeight, 0, 0, 0};
int offset = delta * -1;

// Multiplying CheckedNumeric / FX_SAFE_* by -1:
FX_SAFE_INT32 safe_index = index_value;
if (is_negative) {
  safe_index *= -1;
}
```

Good:

```cpp
// Use unary minus directly for scalar expressions:
static constexpr FS_MATRIX kBitmapMatrix{
    0, -kScaleX * kBitmapWidth, kScaleY * kBitmapHeight, 0, 0, 0};
int offset = -delta;

// Use unary negation for CheckedNumeric / FX_SAFE_* types:
FX_SAFE_INT32 safe_index = index_value;
if (is_negative) {
  safe_index = -safe_index;
}
```
