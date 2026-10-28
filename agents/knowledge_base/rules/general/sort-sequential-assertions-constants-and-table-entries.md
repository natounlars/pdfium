---
name: pdfium/sort-sequential-assertions-constants-and-table-entries
description: When defining sequential lists of assertions, constants, or lookup table entries, keep entries sorted consistently by key, name, or value
rubric: readability
severity: nit
---

**Rule.** Keep sequential series of compile-time assertions, named constants,
enum entries, or static lookup table rows sorted in a consistent, predictable
order (such as alphabetically by identifier/key name or numerically by
hash/value). Do not append new assertions or table entries arbitrarily out of
order.

**Why.** Maintaining a consistent ordering across related assertions and table
entries makes duplicate or missing keys immediately obvious, simplifies visual
scanning, and prevents accidental redundant entries.

## Examples

Bad:

```cpp
static_assert(HashNormalizeFontName("Arial") == 0x058c5083);
static_assert(HashNormalizeFontName("Serif") == 0x0684317d);
static_assert(HashNormalizeFontName("Verdana") == 0x14ee2d13);
static_assert(HashNormalizeFontName("Courier") == 0x3918fe2d);
```

Good:

```cpp
static_assert(HashNormalizeFontName("Arial") == 0x058c5083);
static_assert(HashNormalizeFontName("Baskerville") == 0x3d49f40e);
static_assert(HashNormalizeFontName("Courier") == 0x3918fe2d);
static_assert(HashNormalizeFontName("Courier New") == 0x83746053);
```
