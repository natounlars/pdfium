---
name: pdfium/guard-against-division-by-zero-in-range-normalization
description: When normalizing or remapping values across a range via (val - min) / (max - min), check for equal bounds to prevent division by zero
rubric: correctness
severity: should_fix
---

**Rule.** When normalizing, mapping, or interpolating values across a range via
`(val - min) / (max - min)` or dividing by a dynamic range delta, check for
equal bounds (`min == max`) or zero divisor before dividing. Return a fallback
value (such as `0.0f` or the lower bound) or early-exit on degenerate ranges to
prevent division by zero and NaN results.

**Why.** Degenerate, uniform, or untrusted input stream data (such as identical
minimum and maximum bounds in PDF shading definitions, color spaces, or
coordinate bounds) results in `max - min == 0`. Dividing without an equal-bounds
guard causes floating-point division by zero, yielding `NaN` or infinity and
corrupting downstream graphics and rendering calculations.

## Examples

Bad:

```cpp
float ComponentToShadingIndex(float c, float c_min, float c_max) {
  return ((c - c_min) / (c_max - c_min)) * (kShadingSteps - 1);
}
```

Good:

```cpp
float ComponentToShadingIndex(float c, float c_min, float c_max) {
  if (c_min == c_max) {
    return 0.0f;
  }
  return ((c - c_min) / (c_max - c_min)) * (kShadingSteps - 1);
}
```
