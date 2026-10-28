---
name: pdfium/prefer-hypot-for-euclidean-norm
description: When calculating 2D vector lengths, Euclidean norms, or point distances, use hypotf() or std::hypot() instead of manual sqrt(pow()) or sqrt(x*x + y*y)
rubric: readability
severity: nit
---

**Rule.** When computing 2D vector lengths, Euclidean norms, or Euclidean
distances, use `hypotf()` (or `std::hypot()`) rather than open-coding with
`sqrt(pow(x, 2.0) + pow(y, 2.0))` or `sqrt(x * x + y * y)`. Avoid calling
generic `pow()` with exponent `2.0` when squaring values.

**Why.** `hypotf()` and `std::hypot()` are clearer, avoid the overhead of
generic `pow()`, and are implemented to prevent intermediate arithmetic overflow
and underflow when squaring and summing vector components.

## Examples

Bad:

```cpp
// Bad: Manual sqrt(pow()) is verbose, inefficient, and prone to overflow.
float output_width =
    std::ceil(sqrt(pow(image_matrix.a, 2.0) + pow(image_matrix.c, 2.0)));
float distance = std::sqrt(dx * dx + dy * dy);
```

Good:

```cpp
// Good: hypotf() / std::hypot() is concise, fast, and numerically safe.
float output_width = std::ceil(hypotf(image_matrix.a, image_matrix.c));
float distance = std::hypot(dx, dy);
```
