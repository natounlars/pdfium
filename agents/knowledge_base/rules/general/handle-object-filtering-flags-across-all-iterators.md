---
name: pdfium/handle-object-filtering-flags-across-all-iterators
description: When introducing or checking an object status or filtering flag, audit and update all companion collection traversals to handle the flag consistently
rubric: correctness
severity: should_fix
---

**Rule.** When introducing, modifying, or checking an object status or filtering
flag (such as active/inactive, enabled, visible, or valid state), audit and
update all companion loops, helper functions, and aggregations that iterate over
collections of those objects. Ensure every collection traversal consistently
checks and respects the filtering flag (e.g. continuing past inactive objects)
rather than only updating the single loop targeted by initial tests.

**Why.** Updating only a subset of collection traversals leaves companion
operations (such as resource dictionary updates, bounding box computations, text
extraction, rendering, or stream serialization) processing invalid or inactive
objects. Handling filtering flags inconsistently across loops leads to redundant
work, corrupted output, or runtime logic errors.

## Examples

Bad:

```cpp
// Only filtering inactive objects in one traversal while companion loops omit the check:
void CPDF_PageContentGenerator::UpdateResourcesDict() {
  ResourcesMap seen_resources;
  for (auto& page_object : m_pageObjects) {
    RecordPageObjectResourceUsage(page_object, seen_resources);
  }
}
```

Good:

```cpp
// Consistently skipping inactive objects across all collection traversal loops:
void CPDF_PageContentGenerator::UpdateResourcesDict() {
  ResourcesMap seen_resources;
  for (auto& page_object : m_pageObjects) {
    if (!page_object->IsActive()) {
      continue;
    }
    RecordPageObjectResourceUsage(page_object, seen_resources);
  }
}
```
