---
name: pdfium/omit-redundant-isfinite-before-is-value-in-range
description: When validating floating-point values with pdfium::IsValueInRangeForNumericType, omit redundant std::isfinite checks because the range helper already rejects non-finite values
rubric: readability
severity: nit
---

**Rule.** Do not add redundant std::isfinite() or isfinite() checks when
validating floating-point values with pdfium::IsValueInRangeForNumericType<T>().
Rely directly on IsValueInRangeForNumericType<T>(), which already rejects
non-finite values (such as NaN, +infinity, and -infinity).

**Why.** pdfium::IsValueInRangeForNumericType<Dst>(src) verifies that the source
value falls strictly within the representable numeric range of Dst and
automatically treats non-finite floating-point values (NaN, +inf, -inf) as out
of range. Preceding or combining it with explicit std::isfinite() checks adds
duplicate conditions and visual clutter.

## Examples

Bad:

```cpp
if (!std::isfinite(value) ||
    !pdfium::IsValueInRangeForNumericType<int>(value)) {
  return std::nullopt;
}
return static_cast<int>(value);
```

Good:

```cpp
if (!pdfium::IsValueInRangeForNumericType<int>(value)) {
  return std::nullopt;
}
return static_cast<int>(value);
```
