---
name: pdfium/reuse-composite-predicate-helpers
description: When evaluating compound conditions or variant checks where dedicated predicate helpers exist, reuse the helper function instead of open-coding disjunctions
rubric: readability
severity: nit
---

**Rule.** Prefer reusing existing helper functions or predicates that
encapsulate composite condition checks (such as variant or mode queries) instead
of open-coding duplicate compound boolean expressions (`||` or `&&`). When
multiple checks frequently co-occur or represent a logical category, use or
introduce a dedicated predicate helper to keep condition logic centralized and
readable.

**Why.** Open-coding duplicate disjunctions or conjunctions across multiple call
sites creates boilerplate, harms readability, and risks inconsistencies when new
variants or modes are added. Centralizing composite checks in helper functions
ensures changes to variant classifications only need to be updated in one place.

## Examples

Bad:

```cpp
// Bad: Open-coding disjunction of renderer variant checks.
if (CFX_DefaultRenderDevice::SkiaIsDefaultRenderer() ||
    CFX_DefaultRenderDevice::SkiaPathsIsDefaultRenderer()) {
  Flush(true);
}
```

Good:

```cpp
// Good: Reusing dedicated composite helper encapsulates variant logic.
if (IsSkiaVariant()) {
  Flush(true);
}
```
