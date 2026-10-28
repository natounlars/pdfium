---
name: pdfium/use-monostate-for-empty-variant-state
description: When representing uninitialized, empty, or error states for std::variant or enclosing structs, use std::monostate instead of wrapping in std::unique_ptr or std::optional
rubric: safety
severity: nit
---

**Rule.** When representing an optional, empty, uninitialized, or error state
for a `std::variant` (or `absl::variant`), or for a struct that primarily
encapsulates a variant payload, include `std::monostate` as an alternative
(typically the first alternative) rather than wrapping the variant or struct in
`std::unique_ptr` or `std::optional`. Return and store such variants and structs
by value directly in containers (e.g., `std::vector<SubTable>`), avoiding heap
allocation and `nullptr` checks solely to signal parse or lookup failure.

**Why.** Wrapping a `std::variant` or its enclosing struct in `std::unique_ptr`
introduces unnecessary heap allocation overhead, lifetime complexity, and
pointer indirection solely to express an empty or invalid state. Adding
`std::monostate` makes the variant default-constructible in an empty/error
state, enabling efficient by-value semantics, contiguous container storage
without per-element allocations, and direct validity checks.

## Examples

Bad:

```cpp
// Pattern 1: Wrapping variant in unique_ptr solely for an empty state.
struct GlyphCoverage {
  std::unique_ptr<std::variant<DataVector<uint16_t>, std::vector<RangeRecord>>> coverage;
};

// Pattern 2: Wrapping struct in unique_ptr / returning nullptr on error.
struct SubTable {
  std::variant<int16_t, DataVector<uint16_t>> table_data;
};
using SubTables = std::vector<std::unique_ptr<SubTable>>;

std::unique_ptr<SubTable> ParseSingleSubst(pdfium::span<const uint8_t> raw) {
  if (raw.empty()) return nullptr;
  return std::make_unique<SubTable>();
}
```

Good:

```cpp
// Pattern 1: Inline by-value variant with monostate for empty state.
struct GlyphCoverage {
  std::variant<std::monostate, DataVector<uint16_t>, std::vector<RangeRecord>> coverage;
};

// Pattern 2: Value struct using monostate for default/error state.
struct SubTable {
  std::variant<std::monostate, int16_t, DataVector<uint16_t>> table_data;
};
using SubTables = std::vector<SubTable>;

SubTable ParseSingleSubst(pdfium::span<const uint8_t> raw) {
  SubTable subtable;
  if (raw.empty()) return subtable;  // table_data holds std::monostate.
  return subtable;
}
```
