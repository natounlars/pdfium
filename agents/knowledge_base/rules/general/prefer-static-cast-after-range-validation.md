---
name: pdfium/prefer-static-cast-after-range-validation
description: When numeric values are already validated by IsValueInRangeForNumericType, explicit bounds checks, or preceding assertions (CHECK_GE), use static_cast instead of redundant checked_cast
rubric: readability
severity: should_fix
---

**Rule.** When a numeric value is already validated or guaranteed to be within
range (such as inside a conditional branch guarded by
`pdfium::IsValueInRangeForNumericType<T>()`, explicit bounds checks, or
preceding assertions like `CHECK_GE()`), use `static_cast<T>()` rather than
`checked_cast<T>()` to convert it. Reserve `checked_cast<T>()` for conversions
where the source value has not yet been validated and requires a runtime
assertion.

**Why.** When conditional checks (like `IsValueInRangeForNumericType<T>()`) or
preceding assertions guarantee that a numeric value is non-negative and fits
within the destination type, performing `checked_cast<T>()` incurs redundant
runtime checks. Using `static_cast<T>()` clearly communicates that the
conversion is known to be safe without duplicating validation logic or asserting
twice.

## Examples

Bad:

```cpp
// Guarded by IsValueInRangeForNumericType
if (pdfium::IsValueInRangeForNumericType<int>(dest_width) &&
    pdfium::IsValueInRangeForNumericType<int>(dest_height)) {
  use_interpolate_bilinear = CStretchEngine::UseInterpolateBilinear(
      options, pdfium::checked_cast<int>(dest_width),
      pdfium::checked_cast<int>(dest_height), width, height);
}

// Guarded by preceding assertion
CHECK_GE(item_index, 0);
for (const auto& item :
     pdfium::span(items_)
         .subspan(pdfium::checked_cast<size_t>(item_index))) {
  ProcessItem(item);
}
```

Good:

```cpp
// Guarded by IsValueInRangeForNumericType
if (pdfium::IsValueInRangeForNumericType<int>(dest_width) &&
    pdfium::IsValueInRangeForNumericType<int>(dest_height)) {
  use_interpolate_bilinear = CStretchEngine::UseInterpolateBilinear(
      options, static_cast<int>(dest_width),
      static_cast<int>(dest_height), width, height);
}

// Guarded by preceding assertion
CHECK_GE(item_index, 0);
for (const auto& item :
     pdfium::span(items_)
         .subspan(static_cast<size_t>(item_index))) {
  ProcessItem(item);
}
```
