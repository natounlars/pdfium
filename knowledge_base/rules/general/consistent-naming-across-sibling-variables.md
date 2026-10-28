---
name: pdfium/consistent-naming-across-sibling-variables
description: Maintain consistent naming patterns, word order, modifier placement, and abbreviations (such as dst vs dest or src vs source) across related sibling variables
rubric: readability
severity: nit
---

**Rule.** When declaring or modifying sibling or related variables, parameters,
struct fields, or companion state across scopes and data flows, use consistent
naming patterns, abbreviations, word ordering, and modifier positions. Do not
mix disparate naming styles (e.g., prefix vs. suffix modifiers such as
`prev_value` alongside `val_current` and `row_prev`) or alternate between
different abbreviations for the same concept (e.g., mixing `dst_` and `dest_`,
or `src_` and `source_`). Choose one canonical naming structure and abbreviation
and apply it uniformly across all associated buffers, spans, pointers, and
indices.

**Why.** Inconsistent naming patterns, asymmetric modifier placement, divergent
word ordering, and mixed abbreviations across related variables or parallel
operations increase cognitive overhead, introduce visual noise, and obscure
symmetric relationships and data flows.

## Examples

Bad:

```cpp
// Mixing prefix and suffix modifiers:
uint32_t prev_value = pImage->GetPixel(1, row_prev);
prev_value |= pImage->GetPixel(0, row_prev) << 1;
uint32_t val_current = 0;

// Mixing different abbreviations for the same concept:
auto dst_span = fxcrt::reinterpret_span<uint32_t>(dest_buf);
uint32_t* dest_scan = dst_span.first(dword_count).data();
```

Good:

```cpp
// Consistent suffix modifiers and naming pattern:
uint32_t val_prev = pImage->GetPixel(1, row_prev);
val_prev |= pImage->GetPixel(0, row_prev) << 1;
uint32_t val_current = 0;

// Consistent abbreviation for destination buffers and scans:
auto dst_span = fxcrt::reinterpret_span<uint32_t>(dst_buf);
uint32_t* dst_scan = dst_span.first(dword_count).data();
```
