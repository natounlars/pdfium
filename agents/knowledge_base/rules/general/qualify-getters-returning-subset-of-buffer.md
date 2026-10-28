---
name: pdfium/qualify-getters-returning-subset-of-buffer
description: When returning a span over only the valid or populated subset of a buffer, qualify the getter name (e.g. GetValidFoo) instead of unqualified GetFoo.
rubric: readability
severity: nit
---

**Rule.** Name getters that return a span covering only the populated, active,
or valid portion of an internal container (such as
pdfium::make_span(m_Luts).first(m_lut)) with descriptive qualifiers like
GetValid*() or GetActive*(). Do not use unqualified names like GetFoo() that
misleadingly imply the entire backing storage is returned.

**Why.** An unqualified getter name implies access to the full underlying
container. Qualifying the getter name with Valid or Active signals to callers
that the returned span represents only a subset of initialized elements.

## Examples

Bad:

```cpp
// Misleadingly implies the entire m_Luts array is returned.
pdfium::span<const LutsData> GetLuts() const {
  return pdfium::make_span(m_Luts).first(m_lut);
}
```

Good:

```cpp
// Clearly signals that only the populated/valid elements are returned.
pdfium::span<const LutsData> GetValidLuts() const {
  return pdfium::make_span(m_Luts).first(m_lut);
}
```
