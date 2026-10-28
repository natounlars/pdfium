---
name: pdfium/use-processed-container-size-in-post-operations
description: When reporting item counts or notifying observers after iterating a processed container, query the processed container's size rather than the initial input container
rubric: readability
severity: should_fix
---

**Rule.** When reporting counts, notifying observers, or logging after
processing a local container of items, pass the size of the container that was
actually operated on rather than referring back to the initial input container.
Keep follow-up count queries consistent with the immediate local collection that
was iterated over.

**Why.** Using the container that was actually iterated over ensures consistency
across sequential statements and prevents bugs if intermediate filtering,
deduplication, or validation causes the processed collection to diverge from the
input container.

## Examples

Bad:

```cpp
// BAD: Referencing the initial input parameter instead of the processed local container.
for (size_t i = 0; i < pages_to_move.size(); ++i) {
  if (!InsertNewPage(i + dest_page_index, pages_to_move[i])) {
    return false;
  }
}
if (extension) {
  extension->PagesInserted(dest_page_index, (int)page_indices.size());
}
```

Good:

```cpp
// GOOD: Consistently query the container that was actually iterated over.
for (size_t i = 0; i < pages_to_move.size(); ++i) {
  if (!InsertNewPage(i + dest_page_index, pages_to_move[i])) {
    return false;
  }
}
if (extension) {
  extension->PagesInserted(dest_page_index, pages_to_move.size());
}
```
