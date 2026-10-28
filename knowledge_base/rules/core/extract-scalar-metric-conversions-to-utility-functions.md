---
name: pdfium/core/extract-scalar-metric-conversions-to-utility-functions
description: When implementing pure metric, unit, or coordinate conversions that depend only on scalar inputs, define standalone utility functions instead of class member methods
rubric: design
severity: should_fix
---

**Rule.** Extract pure metric, unit, or coordinate conversion calculations that
depend only on scalar inputs (such as font metrics, scaling factors, or upem)
into standalone utility functions rather than coupling them as member methods on
heavy class interfaces (such as CFX_Face or CFX_Font). Pass required scalar
values as explicit parameters to allow standalone reuse and unit testing.

**Why.** Member methods on heavy class interfaces unnecessarily couple pure
arithmetic and conversion calculations to class instances, forcing callers and
unit tests to instantiate or mock complex objects. Standalone utility functions
decouple the calculation logic, simplify independent testing, and allow reuse
across different subsystems and drivers.

## Examples

Bad:

```cpp
// Inside CFX_Face class:
int TT2PDF(FT_Pos m) const {
  int upm = GetUnitsPerEm();
  if (upm == 0) {
    return pdfium::base::saturated_cast<int>(m);
  }
  return pdfium::base::saturated_cast<int>((m * 1000.0 + upm / 2) / upm);
}
```

Good:

```cpp
// Free function in core/fxge/fx_font.h:
int NormalizeFontMetric(int64_t value, uint16_t upem) {
  if (upem == 0) {
    return pdfium::base::saturated_cast<int>(value);
  }
  return pdfium::base::saturated_cast<int>((value * 1000 + upem / 2) / upm);
}
```
