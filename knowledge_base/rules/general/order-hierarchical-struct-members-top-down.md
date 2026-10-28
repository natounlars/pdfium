---
name: pdfium/order-hierarchical-struct-members-top-down
description: When declaring struct or class members holding related hierarchical objects, order fields in top-down traversal order from root to leaf
rubric: readability
severity: nit
---

**Rule.** When declaring struct or class data members that represent nodes in an
object hierarchy or graph, order them in logical top-down traversal order (from
root and parent objects down to child and leaf objects) rather than arbitrary or
bottom-up order.

**Why.** Arranging related hierarchical members in top-down traversal order
mirrors the logical structure and navigation path of the object graph, making
the data model easier to understand and reason about during initialization,
traversal, and debugging.

## Examples

Bad:

```cpp
struct SubsetCandidate {
  RetainPtr<const CPDF_Stream> font_stream;
  RetainPtr<const CPDF_Dictionary> root_font;
  RetainPtr<const CPDF_Dictionary> cid_font;
  RetainPtr<const CPDF_Dictionary> descriptor;
};
```

Good:

```cpp
struct SubsetCandidate {
  RetainPtr<const CPDF_Dictionary> root_font;
  RetainPtr<const CPDF_Dictionary> cid_font;
  RetainPtr<const CPDF_Dictionary> descriptor;
  RetainPtr<const CPDF_Stream> font_stream;
};
```
