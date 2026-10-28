---
name: pdfium/omit-redundant-subsumed-conditions
description: When writing compound boolean expressions comparing unsigned or non-negative quantities, omit redundant checks like a > 0 that are logically subsumed by a > b
rubric: readability
severity: nit
---

**Rule.** Do not include redundant checks in compound boolean expressions when
one condition logically subsumes another. When comparing non-negative quantities
or unsigned integers (such as size_t or uint32_t), omit explicit non-zero guards
like a > 0 or a != 0 when a > b already implies a > 0.

**Why.** Because unsigned integers and non-negative counts are guaranteed to be
greater than or equal to zero (b >= 0), the condition a > b mathematically
guarantees a > 0. Retaining the subsumed check adds visual clutter, increases
cognitive load, and obscures the core intent of the comparison.

## Examples

Bad:

```cpp
if (nR2L > 0 && nR2L > nL2R) {
  SetOverallDirectionRight();
}
```

Good:

```cpp
if (nR2L > nL2R) {
  SetOverallDirectionRight();
}
```
