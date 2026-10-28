---
name: pdfium/avoid-temporary-containers-for-sequential-index-iteration
description: When iterating over contiguous sequential index ranges, use a simple loop counter instead of allocating or constructing temporary index containers
rubric: design
severity: nit
---

**Rule.** Do not allocate or construct containers (such as `std::vector<int>` or
`std::array`) solely to iterate over contiguous sequential index ranges. Use a
direct loop counter instead of indexing through an artificial sequence
container.

**Why.** Constructing and allocating temporary containers solely to hold
contiguous index sequences adds unnecessary memory allocation, runtime overhead,
and indirection. Direct loop counters are simpler, faster, and more readable.

## Examples

Bad:

```cpp
// Constructing a vector solely to iterate over sequential indices.
std::vector<int> line_order = {0, 1, 2, 3};
for (size_t i = 0; i < line_order.size() - 1; ++i) {
  EXPECT_LT(section.GetWordFromArray(line_order[i])->fWordX,
            section.GetWordFromArray(line_order[i + 1])->fWordX);
}
```

Good:

```cpp
// Iterating directly over index range with a loop counter.
for (int i = 0; i < 3; ++i) {
  EXPECT_LT(section.GetWordFromArray(i)->fWordX,
            section.GetWordFromArray(i + 1)->fWordX);
}
```
