---
name: pdfium/validate-normalized-float-bounds
description: When validating normalized values like floating-point color components in [0.0, 1.0], verify both lower and upper bounds (< 0.0 and > 1.0) to reject negative and overflow inputs
rubric: correctness
severity: should_fix
---

**Rule.** When validating values constrained to the normalized unit interval
[0.0, 1.0] (such as floating-point RGB/CMYK color components or alpha values),
check both the upper bound (> 1.0f) and the lower bound (< 0.0f) before
accepting or converting the values. Do not check only the upper bound or assume
floating-point components are non-negative.

**Why.** PDF specifications and color models require normalized color and
opacity components to lie strictly within [0.0, 1.0]. Checking only the upper
bound allows negative values to pass validation, resulting in corrupt rendering,
calculation errors, or invalid color values being exposed to callers.

## Examples

Bad:

```cpp
// Flawed: only checks upper bound, allowing negative values to pass.
if (color->red > 1.0f || color->green > 1.0f || color->blue > 1.0f) {
  return false;
}
*R = color->red;
*G = color->green;
*B = color->blue;
```

Good:

```cpp
// Correct: verifies both upper and lower bounds.
if (color->red > 1.0f || color->green > 1.0f || color->blue > 1.0f ||
    color->red < 0.0f || color->green < 0.0f || color->blue < 0.0f) {
  return false;
}
*R = color->red;
*G = color->green;
*B = color->blue;
```
