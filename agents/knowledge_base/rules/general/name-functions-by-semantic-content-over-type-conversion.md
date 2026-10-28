---
name: pdfium/name-functions-by-semantic-content-over-type-conversion
description: When naming helper functions or methods, name them after their semantic purpose or retrieved content rather than return types or mechanical conversions
rubric: readability
severity: should_fix
---

**Rule.** Name functions and helper methods after the semantic content they
produce or high-level action they perform rather than their low-level
implementation details, intermediate data structures, or return types (e.g.,
`GetDataToCurrentPosition()` rather than `SubspanToByteStringView()`). Callers
understand return types from context and method signatures, but naming after
mechanical conversions obscures the data's meaning.

**Why.** Naming methods after data structure conversions or return types leaks
implementation details and obscures what domain data is actually being computed
or retrieved. Describing the semantic purpose makes call sites self-explanatory
and decouples the method's name from internal representation changes.

## Examples

Bad:

```cpp
// Bad: Named after low-level span conversion and return type.
ByteStringView SubspanToByteStringView(uint32_t start_position) const {
  return pdfium::as_string_view(
      data_span_.subspan(start_position, pos_ - start_position));
}
```

Good:

```cpp
// Good: Named after the semantic data being extracted up to current position.
ByteStringView GetDataToCurrentPosition(uint32_t start_position) const {
  return pdfium::as_string_view(
      data_span_.subspan(start_position, pos_ - start_position));
}
```
