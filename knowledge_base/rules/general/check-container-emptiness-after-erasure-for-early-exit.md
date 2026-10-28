---
name: pdfium/check-container-emptiness-after-erasure-for-early-exit
description: When conditionally erasing elements from a container in a loop with an early exit on emptiness, check .empty() inside the erasure block rather than on every iteration
rubric: safety
severity: nit
---

**Rule.** When looping over items to conditionally erase or remove elements from
a container with an early exit on emptiness, nest the .empty() or IsEmpty()
check inside the conditional erasure branch rather than checking unconditionally
on every iteration. Emptiness cannot change on iterations where no erasure
occurs, so placing the exit check inside the mutation block eliminates redundant
per-iteration checks.

**Why.** If a container is only mutated conditionally during iteration, its
emptiness remains unchanged across iterations where nothing was erased. Checking
for emptiness inside the erasure branch avoids redundant method calls and
condition evaluations on non-mutating loop iterations.

## Examples

Bad:

```cpp
for (size_t j = 0; j < items->size(); ++j) {
  RetainPtr<const CPDF_Dictionary> item = items->GetDictAt(j);
  if (item) {
    widget_items.erase(item);
  }
  if (widget_items.empty()) {
    return;
  }
}
```

Good:

```cpp
for (size_t j = 0; j < items->size(); ++j) {
  RetainPtr<const CPDF_Dictionary> item = items->GetDictAt(j);
  if (item) {
    widget_items.erase(item);
    if (widget_items.empty()) {
      return;
    }
  }
}
```
