---
name: pdfium/handle-zero-divisor-before-division
description: When performing arithmetic, scaling, or color calculations with potential zero divisors, handle edge cases directly inside helper functions rather than branching at callers
rubric: design
severity: should_fix
---

**Rule.** When performing division in arithmetic, scaling, coordinate, or color
calculations where a divisor can be zero, validate and handle zero divisors
directly inside the arithmetic helper function (such as returning early with an
appropriate fallback value or matte color). Avoid requiring callers to pre-check
or duplicate defensive branches across multiple call sites before invoking the
helper.

**Why.** Encapsulating zero-divisor checks within the helper ensures the
calculation is robust across all call paths, prevents undefined integer division
or floating-point NaN/infinity propagation, and eliminates duplicated defensive
branching at call sites.

## Examples

Bad:

```cpp
// Bad: helper divides without checking zero divisor, forcing callers to duplicate branches:
constexpr uint8_t UnmixColor(uint8_t color, uint8_t matte, uint8_t alpha) {
  float out = (static_cast<float>(color) - matte) * 255.0f / alpha + matte;
  return static_cast<uint8_t>(std::clamp(out, 0.0f, 255.0f));
}

// Caller must branch:
if (alpha == 0) {
  out.r = matte_r;
  out.g = matte_g;
  out.b = matte_b;
} else {
  out.r = UnmixColor(r, matte_r, alpha);
  out.g = UnmixColor(g, matte_g, alpha);
  out.b = UnmixColor(b, matte_b, alpha);
}
```

Good:

```cpp
// Good: helper handles zero divisor internally, simplifying callers:
constexpr uint8_t UnmixColor(uint8_t color, uint8_t matte, uint8_t alpha) {
  if (alpha == 0) {
    return matte;
  }
  float out = (static_cast<float>(color) - matte) * 255.0f / alpha + matte;
  return static_cast<uint8_t>(std::clamp(out, 0.0f, 255.0f));
}

// Caller invokes helper directly:
out.r = UnmixColor(r, matte_r, alpha);
out.g = UnmixColor(g, matte_g, alpha);
out.b = UnmixColor(b, matte_b, alpha);
```
