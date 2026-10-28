---
name: pdfium/prefer-direct-if-over-inverted-continue-in-simple-loops
description: When a loop body performs only a single conditional action, prefer a direct positive if condition over an inverted continue guard clause
rubric: readability
severity: nit
---

**Rule.** When a loop body consists solely of a single conditional operation,
prefer wrapping the operation directly in a positive if (condition) block
instead of using an inverted guard clause with an early continue.

**Why.** In trivial or single-statement loop bodies, testing the positive
condition directly is more concise and readable than introducing control flow
inversion with an early continue.

## Examples

Bad:

```cpp
for (const auto& it : locker) {
  if (!IsValidViewerPreferencesObject(it.second)) {
    continue;
  }
  cloned_dict->SetFor(it.first, it.second->Clone());
}
```

Good:

```cpp
for (const auto& it : locker) {
  if (IsValidViewerPreferencesObject(it.second)) {
    cloned_dict->SetFor(it.first, it.second->Clone());
  }
}
```
