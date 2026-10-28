---
name: pdfium/prefer-span-to-avoid-container-conversions
description: When accepting contiguous sequences or performing sorted membership lookups, take pdfium::span instead of constructing intermediate containers like std::set, querying via std::binary_search
rubric: safety
severity: should_fix
---

**Rule.** Prefer accepting `pdfium::span<const T>` (or `pdfium::span<T>`) for
contiguous sequence parameters rather than requiring callers to convert existing
containers into intermediate collections (such as `std::set`,
`std::unordered_set`, or `std::vector`). When performing membership lookups on
an already-sorted collection, pass a span and query it directly using
`std::binary_search`, `std::ranges::binary_search`, or `std::lower_bound`
instead of copying elements into an associative container.

**Why.** Constructing temporary node-based or dynamic collections (such as
building a `std::set` from a `std::vector`) incurs redundant heap allocations,
element copies, and conversion overhead. Accepting `pdfium::span` allows callers
to pass contiguous containers or arrays directly with zero copies. For sorted
inputs, binary search over a contiguous span achieves O(log N) lookup time with
zero allocation overhead and superior cache locality.

## Examples

Bad:

```cpp
// Caller converts sorted vector to intermediate std::set for membership checks:
font_obj_overrides = subsetter.GenerateObjectOverrides(
    std::set<uint32_t>(sorted_obj_nums.begin(), sorted_obj_nums.end()));

// Callee requires intermediate container by const reference:
std::map<uint32_t, RetainPtr<const CPDF_Object>> GenerateObjectOverrides(
    const std::set<uint32_t>& obj_nums) {
  if (obj_nums.contains(target_id)) {
    // ...
  }
}
```

Good:

```cpp
// Caller passes contiguous sorted container directly as a view:
font_obj_overrides = subsetter.GenerateObjectOverrides(sorted_obj_nums);

// Callee accepts span and queries via binary search:
std::map<uint32_t, RetainPtr<const CPDF_Object>> GenerateObjectOverrides(
    pdfium::span<const uint32_t> obj_nums) {
  if (std::ranges::binary_search(obj_nums, target_id)) {
    // ...
  }
}
```
