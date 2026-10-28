---
name: pdfium/avoid-redundant-size-check-before-fetching-container
description: When retrieving and inspecting a container from an object, avoid calling a separate size getter first; fetch the container directly and check its empty() or size()
rubric: readability
severity: nit
---

**Rule.** When retrieving and operating on a container from an object, avoid
calling a separate size or count getter (such as GetSize() or GetLineDashSize())
immediately before retrieving the container. Retrieve the container directly and
check its .empty() or .size().

**Why.** Calling a separate size or count getter before retrieving the container
performs redundant object state inspection and adds unnecessary boilerplate.
Querying the retrieved container directly simplifies control flow and keeps
emptiness checks local to the container usage.

## Examples

Bad:

```cpp
if (pPageObj->m_GraphState.GetLineDashSize()) {
  std::vector<float> dash_array = pPageObj->m_GraphState.GetLineDashArray();
  // Process non-empty dash array...
}
```

Good:

```cpp
std::vector<float> dash_array = pPageObj->m_GraphState.GetLineDashArray();
if (!dash_array.empty()) {
  // Process non-empty dash array...
}
```
