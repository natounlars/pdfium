---
name: pdfium/group-related-clauses-in-compound-conditions
description: When writing compound boolean expressions checking multiple variables or iterators, group clauses querying the same entity together rather than interleaving checks across different objects
rubric: readability
severity: nit
---

**Rule.** In compound boolean expressions (using `&&` or `||`), group condition
clauses that query properties or state of the same object, iterator, or variable
together. Do not interleave checks across different entities.

**Why.** Grouping condition clauses by entity clarifies the prerequisites for
each object at a glance, reduces cognitive overhead, and prevents subtle logic
bugs caused by fragmented state validation.

## Examples

Bad:

```cpp
// Bad: checks on cur_it are split apart across new_it.
if (cur_it->second.type == ObjectType::kNormal &&
    new_it->second.type == ObjectType::kNormal &&
    cur_it->second.is_object_stream_flag) {
  new_it->second.is_object_stream_flag = true;
}
```

Good:

```cpp
// Good: clauses checking cur_it are grouped consecutively.
if (new_it->second.type == ObjectType::kNormal &&
    cur_it->second.type == ObjectType::kNormal &&
    cur_it->second.is_object_stream_flag) {
  new_it->second.is_object_stream_flag = true;
}
```
