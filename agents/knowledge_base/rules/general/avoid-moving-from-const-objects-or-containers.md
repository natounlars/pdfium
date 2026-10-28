---
name: pdfium/avoid-moving-from-const-objects-or-containers
description: When moving objects or container elements with std::move(), ensure the source is non-const so move constructors are invoked rather than silently falling back to copying
rubric: safety
severity: should_fix
---

**Rule.** Do not pass containers or objects by const reference when intending to
move from them or their elements (such as with std::move() in a range-based for
loop). Pass the source by non-const reference or by value so std::move() yields
an rvalue reference (T&&) and invokes move constructors instead of binding const
T&& to copy constructors.

**Why.** Calling std::move() on a const reference produces a const T&&, which
cannot bind to move constructors and silently falls back to copy constructors.
This prevents intended ownership transfers and introduces unexpected copies and
refcount churn.

## Examples

Bad:

```cpp
void SaveUnusedResources(
    const CPDF_PageObjectHolder::RemovedResourceMap& removed_resources,
    CPDF_PageObjectHolder::RemovedResourceMap& saved_resources) {
  for (auto& entry : removed_resources) {
    saved_resources[entry.first] = std::move(entry.second);
  }
}
```

Good:

```cpp
void SaveUnusedResources(
    CPDF_PageObjectHolder::RemovedResourceMap& removed_resources,
    CPDF_PageObjectHolder::RemovedResourceMap& saved_resources) {
  for (auto& entry : removed_resources) {
    saved_resources[entry.first] = std::move(entry.second);
  }
}
```
