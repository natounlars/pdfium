---
name: pdfium/no-redundant-variant-discriminator
description: When defining data structures using std::variant, do not store redundant tag or format discriminator fields; query active alternatives directly via holds_alternative, get_if, or visit.
rubric: design
severity: should_fix
---

**Rule.** Do not store a separate enum tag, format ID, or discriminator field
alongside a `std::variant` (or `absl::variant`) when the variant alternatives
already distinguish the active state. Avoid creating wrapper structs whose sole
purpose is pairing a variant with a redundant tag. Instead, query the active
type or alternative directly using `std::holds_alternative`, `std::get_if`,
`std::get`, `std::visit`, or `.index()`.

**Why.** `std::variant` is a type-safe tagged union that intrinsically tracks
its active alternative type and index. Storing a separate tag, format ID, or
discriminator field duplicates state, creating risks of desynchronization bugs
between the tag and the variant's actual contents, while introducing unnecessary
member storage and wrapper struct boilerplate.

## Examples

Bad:

```cpp
struct SubTable {
  explicit SubTable(uint16_t format);

  const uint16_t format;
  std::unique_ptr<TCoverageFormatBase> coverage;
  std::variant<int16_t, DataVector<uint16_t>> table_data;
};

// Checking redundant tag field rather than variant directly:
if (sub_table.format == 1) {
  const auto& vec = std::get<DataVector<uint16_t>>(sub_table.table_data);
  // ...
}
```

Good:

```cpp
struct SubTable {
  SubTable();

  std::unique_ptr<TCoverageFormatBase> coverage;
  std::variant<int16_t, DataVector<uint16_t>> table_data;
};

// Check and access active alternative directly:
if (std::holds_alternative<DataVector<uint16_t>>(sub_table.table_data)) {
  const auto& vec = std::get<DataVector<uint16_t>>(sub_table.table_data);
  // ...
}
```
