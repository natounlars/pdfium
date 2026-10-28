---
name: pdfium/return-useful-status-or-void-from-helpers
description: When defining or calling container pruning helpers, return void or post-condition state directly and evaluate container emptiness without gating on mutation flags
rubric: correctness
severity: should_fix
---

**Rule.** When defining helper functions that mutate or recursively prune
containers, avoid returning boolean flags indicating whether mutations occurred;
return void or the container's post-condition state (such as
container->IsEmpty()). When pruning hierarchical child containers at recursive
steps or call sites, evaluate container emptiness directly rather than
conjunction-gating cleanup on mutation return values, which erroneously prevents
initially empty containers from being pruned.

**Why.** Returning mutation flags complicates helper bookkeeping and causes
logic bugs when callers gate pruning on modification status, failing to remove
containers that were already empty before pruning. Returning the post-condition
state directly simplifies call sites and ensures empty containers are reliably
cleaned up.

## Examples

Bad:

```cpp
// Bad: Helper tracks mutation flag; caller gates pruning on mutation status.
bool PruneFieldArray(CPDF_Array* fields, ...) {
  bool pruned = false;
  // ...
  // Bug: if kids was already empty, PruneFieldArray returns false and skips pruning.
  bool prune_field = PruneFieldArray(kids.Get(), ...) && kids->IsEmpty();
  if (prune_field) {
    fields->RemoveAt(i);
    pruned = true;
  }
  return pruned;
}
```

Good:

```cpp
// Good: Helper returns post-condition directly; child emptiness evaluated unconditionally.
bool PruneFieldArray(CPDF_Array* fields, ...) {
  // ...
  PruneFieldArray(kids.Get(), ...);
  if (kids->IsEmpty()) {
    fields->RemoveAt(i);
  }
  return fields->IsEmpty();
}
```
