---
name: pdfium/single-precision-math-functions-for-floats
description: When performing floating-point calculations, use single-precision math functions (e.g., ceilf, sqrtf) for floats, type-matched literals (e.g., 1.0, 255.0f), and direct fractions like 0.5f
rubric: readability
severity: should_fix
---

**Rule.** In floating-point expressions and calculations, use explicit
floating-point literals matching the target precision (e.g., `1.0` for `double`,
`1.0f` or `255.0f` for `float`) instead of bare integer literals (e.g., `1`,
`255`). For single-precision (`float`) calculations, always call
single-precision C/FXSYS math functions (such as `ceilf()`, `floorf()`,
`roundf()`, `truncf()`, `sqrtf()`, `fabsf()`, `powf()`, `sinf()`, `cosf()`, or
`FXSYS_roundf()`) rather than double-precision equivalents (`ceil()`, `floor()`,
`round()`, `sqrt()`, `fabs()`, `pow()`), and use explicit `f`-suffixed literals
(such as `255.0f`, `0.5f`) rather than un-suffixed double literals (such as
`255.0`, `0.5`). Additionally, when representing simple constant fractions (such
as halves or quarters), use direct floating-point literals (such as `0.5f`) or
named constants rather than division expressions like `(1.0f / 2.0f)`.

**Why.** Standard C math functions without an 'f' suffix and floating-point
literals without an 'f' suffix operate in double precision. Using them in float
calculations forces implicit conversions, unintentional promotion of
intermediate subexpressions to double, and narrowing conversions back to float,
introducing runtime overhead and inconsistent precision. Furthermore, using
integer literals in floating-point expressions risks unintended integer division
bugs (e.g., `1 / periods` truncating to 0), and direct fractional literals like
`0.5f` eliminate arithmetic clutter.

## Examples

Bad:

```cpp
// Bad: Double math functions and untyped/integer literals promote float to double.
int dest_width = pdfium::base::checked_cast<int>(ceil(matrix.GetXUnit()));
float distance = sqrt(dx * dx + dy * dy);
float scaled_r = r * 255;
float scaled_g = g * 255.0;
uint32_t color = FXSYS_BGR(FXSYS_roundf(scaled_b * 255),
                           FXSYS_roundf(scaled_g),
                           FXSYS_roundf(scaled_r));

// Bad: Integer division in floating-point expressions and verbose constant division.
double discount = 1 / pow(1 + rate, periods);
float scale = powf(future / present, 1 / periods) - 1;
float midpoint = (1.0f / 2.0f) * (p1.x + p2.x);
```

Good:

```cpp
// Good: Single-precision functions and 'f'-suffixed literals preserve float precision.
int dest_width = pdfium::base::checked_cast<int>(ceilf(matrix.GetXUnit()));
float distance = sqrtf(dx * dx + dy * dy);
float scaled_r = r * 255.0f;
float scaled_g = g * 255.0f;
uint32_t color = FXSYS_BGR(FXSYS_roundf(scaled_b * 255.0f),
                           FXSYS_roundf(scaled_g),
                           FXSYS_roundf(scaled_r));

// Good: Explicit floating literals avoid integer division; direct literal simplifies fraction.
double discount = 1.0 / pow(1.0 + rate, periods);
float scale = powf(future / present, 1.0f / periods) - 1.0f;
float midpoint = 0.5f * (p1.x + p2.x);
```
