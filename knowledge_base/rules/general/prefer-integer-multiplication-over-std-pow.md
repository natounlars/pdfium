---
name: pdfium/prefer-integer-multiplication-over-std-pow
description: When computing integer powers, positional base conversions, or polynomial evaluations, use iterative integer multiplication or Horner's method instead of std::pow()
rubric: safety
severity: blocking
---

**Rule.** When computing integer powers, positional base conversions, or
polynomial indices (especially within hot loops or coordinate/color
transformations), use iterative integer multiplication (such as Horner's method:
`acc = acc * base + digit`) or repeated multiplication instead of `std::pow()`.
Avoid calling floating-point exponentiation functions for integer calculations.

**Why.** `std::pow()` operates on floating-point numbers (`double` or `float`),
incurring substantial computational overhead compared to native integer
multiplication and risking floating-point rounding inaccuracies. In
performance-critical decoding or per-pixel loops, iterative integer arithmetic
is faster, avoids precision loss, and prevents digit-order evaluation errors.

## Examples

Bad:

```cpp
// Bad: using floating-point std::pow() for integer base conversion in a loop.
for (uint32_t c = 0; c < components; ++c) {
  index += std::pow(kNumQuantizedLevels, c) *
           (src_span[src_span_idx + c] / kQuantizationDegree);
}
```

Good:

```cpp
// Good: using Horner's method (iterative multiplication) for integer base conversion.
for (uint32_t c = 0; c < components; ++c) {
  index = index * kNumQuantizedLevels +
          (src_span[src_span_idx + c] / kQuantizationDegree);
}
```
