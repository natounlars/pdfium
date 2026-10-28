---
name: pdfium/fpdfsdk/pass-current-element-in-hierarchy-traversal
description: When iterating over hierarchical collections or dictionary arrays in recursive traversal helpers, pass the current loop element rather than outer target objects
rubric: correctness
severity: should_fix
---

**Rule.** When iterating over a collection (such as PDF dictionary arrays, form
field kids, or node trees) to recursively inspect or modify child nodes, ensure
helper functions pass the current iteration's element rather than the outer
parent or target object. Verify that recursive calls descend into the current
child node and do not inadvertently reuse outer function arguments.

**Why.** Passing the outer target dictionary or parent object repeatedly inside
a loop instead of the current child element fails to traverse the collection's
items, causing missed child processing or infinite recursion.

## Examples

Bad:

```cpp
for (size_t i = 0; i < fields->size(); ++i) {
  RetainPtr<CPDF_Object> obj = fields->GetMutableDirectObjectAt(i);
  // Bug: passing outer pAnnotDict rather than current element obj
  if (TraverseField(pAnnotDict, target_id, visited)) {
    break;
  }
}
```

Good:

```cpp
for (size_t i = 0; i < fields->size(); ++i) {
  RetainPtr<CPDF_Object> obj = fields->GetMutableDirectObjectAt(i);
  if (obj && obj->GetObjNum() == target_id) {
    matches.push_back(i);
  } else if (obj) {
    TraverseField(obj->GetMutableDict(), target_id, visited);
  }
}
```
