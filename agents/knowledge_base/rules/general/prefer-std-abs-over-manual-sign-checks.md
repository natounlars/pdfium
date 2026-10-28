---
name: pdfium/prefer-std-abs-over-manual-sign-checks
description: When computing absolute values of numbers or arithmetic expressions, use std::abs() rather than open-coding ternary operators or manual sign checks
rubric: readability
severity: nit
---

**Rule.** When calculating the absolute value of a signed number or arithmetic
expression, use `std::abs()` rather than open-coding ternary conditional
expressions (such as `x < 0 ? -x : x` or `x >= 0 ? x : -x`) or manual sign
branches.

**Why.** `std::abs()` clearly communicates intent, avoids repeating operand
expressions, and allows compilers to generate optimal branchless instructions.

## Examples

Bad:

```cpp
// Bad: Open-coding absolute values with ternary operators is verbose and error-prone.
const int abs_offset_minutes =
    offset_minutes < 0 ? -offset_minutes : offset_minutes;
const float delta = diff >= 0.0f ? diff : -diff;
```

Good:

```cpp
// Good: std::abs() clearly conveys semantic intent and avoids operand duplication.
const int abs_offset_minutes = std::abs(offset_minutes);
const float delta = std::abs(diff);
```
