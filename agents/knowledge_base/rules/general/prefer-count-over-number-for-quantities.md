---
name: pdfium/prefer-count-over-number-for-quantities
description: When naming identifiers, functions, or methods representing quantities or cardinality, use Count or Size rather than Number, reserving Number for ordinal positions or IDs
rubric: readability
severity: should_fix
---

**Rule.** When naming variables, parameters, data members, constants, functions,
or methods that represent or return a quantity, size, tally, or cardinality of
items, use `_count` / `count` / `Count` or `_size` / `size` / `Size` rather than
`_number` / `number` / `Number` or `number_of_*`. Reserve `_number` / `Number`
(or `_no` / `Num`) strictly for ordinal positions, sequence identifiers, or
object IDs (such as `page_number`, `object_number`, `line_number`, or
`generation_number`).

**Why.** Using `_number` or `Number` for quantities is ambiguous because
'number' commonly denotes an ordinal identifier or index rather than a cardinal
tally. Using `_count` / `Count` or `Size` distinguishes quantities from
identifiers across variables, parameters, and function return types.

## Examples

Bad:

```cpp
// Bad: Using _number or Number for parameters and functions representing quantities.
bool Decode(pdfium::span<uint8_t> dest_buf,
            uint32_t pitch,
            bool swap_rgb,
            uint32_t channel_number);

size_t GetUnicodeNumberByCharcodeForTesting(uint32_t charcode) const;
size_t GetItemNumber() const;
```

Good:

```cpp
// Good: Use count/size for quantities, reserving number for ordinal IDs/indices.
bool Decode(pdfium::span<uint8_t> dest_buf,
            uint32_t pitch,
            bool swap_rgb,
            uint32_t channel_count);

size_t GetUnicodeCountByCharcodeForTesting(uint32_t charcode) const;
size_t GetItemCount() const;
```
