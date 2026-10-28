---
name: pdfium/explicitly-empty-member-containers-on-take
description: When implementing extraction or take methods for member containers, explicitly swap or reset the member instead of relying on std::move alone
rubric: correctness
severity: should_fix
---

**Rule.** When implementing extraction or take methods that move data out of a
member container (such as std::vector, std::map, or std::set), do not rely on
`return std::move(member)` alone to empty the container. Explicitly reset the
member container—by swapping with a default-constructed local container, calling
`.clear()`, or using `std::exchange`—to guarantee that the surviving object is
left with an empty container.

**Why.** Under the C++ standard, moving from a standard library container leaves
it in a valid but unspecified state, with no guarantee that it is empty. If the
enclosing object remains alive after extraction, relying solely on `std::move`
can leave non-empty or undefined remaining state in the member.

## Examples

Bad:

```cpp
std::map<int32_t, CFX_Matrix> CPDF_StreamContentParser::TakeAllCTMs() {
  return std::move(all_ctms_);
}
```

Good:

```cpp
CPDF_PageObjectHolder::CTMMap CPDF_StreamContentParser::TakeAllCTMs() {
  CPDF_PageObjectHolder::CTMMap all_ctms;
  all_ctms.swap(all_ctms_);
  return all_ctms;
}
```
