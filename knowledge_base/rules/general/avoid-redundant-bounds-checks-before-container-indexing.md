---
name: pdfium/avoid-redundant-bounds-checks-before-container-indexing
description: When indexing into bounds-checked containers or pdfium::span, omit redundant manual CHECK or DCHECK bounds assertions prior to element access
rubric: readability
severity: should_fix
---

**Rule.** Do not add redundant manual `CHECK()` or `DCHECK()` bounds assertions
(such as `DCHECK(idx < kSize)`, `CHECK_LT(index, container.size())`, or `CHECK(i
+ 3 < std::size(span))`) immediately prior to indexing into bounds-checked
containers or spans like `pdfium::span`, `std::array`, `std::vector`, or
`DataVector`. Rely on built-in element access bounds validation (`operator[]` or
`at()`) rather than duplicating bounds checks at call sites.

**Why.** Standard containers and spans such as `pdfium::span`, `std::array`,
`std::vector`, and `DataVector` already enforce bounds checking upon element
access (terminating safely via `CHECK()` or runtime hardening on out-of-bounds
accesses). Adding manual `CHECK` or `DCHECK` bounds checks right before
subscript element indexing duplicates internal validation and adds redundant
clutter without providing additional safety.

## Examples

Bad:

```cpp
// Redundant check before span indexing
CHECK(i >= 0 && i + 3 < std::size(b));
uint32_t n = (static_cast<uint32_t>(b[i]) << 24) |
             (static_cast<uint32_t>(b[i + 1]) << 16) |
             (static_cast<uint32_t>(b[i + 2]) << 8) |
             (static_cast<uint32_t>(b[i + 3]));

// Redundant DCHECK before container/array indexing
DCHECK(idx < kNumHuffmanTables);
const HuffmanTable& table = kHuffmanTables[idx];
```

Good:

```cpp
// pdfium::span::operator[] automatically checks bounds and aborts on OOB.
uint32_t n = (static_cast<uint32_t>(b[i]) << 24) |
             (static_cast<uint32_t>(b[i + 1]) << 16) |
             (static_cast<uint32_t>(b[i + 2]) << 8) |
             (static_cast<uint32_t>(b[i + 3]));

// Rely on built-in container bounds checking.
const HuffmanTable& table = kHuffmanTables[idx];
```
