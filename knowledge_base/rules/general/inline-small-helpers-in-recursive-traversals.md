---
name: pdfium/inline-small-helpers-in-recursive-traversals
description: When implementing recursive traversals, inline small single-caller helpers into the main recursive function instead of introducing mutual recursion or forward declarations
rubric: design
severity: should_fix
---

**Rule.** Do not split small, single-caller helper functions out of a recursive
traversal function when doing so creates mutual recursion or requires forward
declarations. Inline lightweight extraction, validation, and child-inspection
logic directly into the caller's traversal loop to keep the recursive control
flow, depth limits, and cycle detection self-contained and clear.

**Why.** Extracting a tiny, single-caller helper that immediately calls back
into the parent recursive function introduces mutual recursion and forces
forward declarations. Inlining the helper logic keeps the recursive structure,
recursion depth tracking, and visited-set cycle checks in a single, cohesive
function.

## Examples

Bad:

```cpp
// Forward declaration required due to mutual recursion.
bool PruneFieldArray(CPDF_Array* fields,
                     const std::set<const CPDF_Dictionary*>& widget_annots,
                     std::set<const CPDF_Dictionary*>& visited,
                     int level);

bool PruneFieldKids(CPDF_Dictionary* field,
                    const std::set<const CPDF_Dictionary*>& widget_annots,
                    std::set<const CPDF_Dictionary*>& visited,
                    int level) {
  RetainPtr<CPDF_Array> kids =
      field->GetMutableArrayFor(pdfium::form_fields::kKids);
  if (!kids || !visited.insert(field).second) {
    return false;
  }
  return PruneFieldArray(kids.Get(), widget_annots, visited, level + 1) &&
         kids->IsEmpty();
}
```

Good:

```cpp
bool PruneFieldArray(CPDF_Array* fields,
                     const std::set<const CPDF_Dictionary*>& widget_annots,
                     std::set<const CPDF_Dictionary*>& visited,
                     int level) {
  // Inlined directly in the traversal loop without a mutually recursive helper.
  RetainPtr<CPDF_Array> kids =
      field->GetMutableArrayFor(pdfium::form_fields::kKids);
  if (kids && visited.insert(field).second) {
    PruneFieldArray(kids.Get(), widget_annots, visited, level + 1);
    prune_field = kids->IsEmpty();
  }
}
```
