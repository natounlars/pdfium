---
name: pdfium/use-row-count-and-column-count-for-2d-array-dimensions
description: When defining constants or aliases for 2D array and table dimensions, use RowCount and ColumnCount instead of ambiguous row entry counts
rubric: readability
severity: nit
---

**Rule.** When defining constants and type aliases for 2D arrays, matrices, or
lookup tables, use standard `k<Name>RowCount` and `k<Name>ColumnCount`
terminology (e.g., `kFooColumnCount` for the number of elements per row) instead
of ambiguous or verbose identifiers such as `kFooRowEntryCount` or
`kFooEntries`.

**Why.** Standard row and column count terminology immediately clarifies 2D
table dimensions and indexing. Ambiguous names like 'entry count' or 'row size'
obscure whether a constant refers to the total table size, the number of rows,
or the number of items per row.

## Examples

Bad:

```cpp
constexpr size_t kJpFontFamilyRowEntryCount = 4;
using JpFontFamilyRow = std::array<const char*, kJpFontFamilyRowEntryCount>;
```

Good:

```cpp
constexpr size_t kJpFontFamilyColumnCount = 4;
using JpFontFamilyRow = std::array<const char*, kJpFontFamilyColumnCount>;
```
