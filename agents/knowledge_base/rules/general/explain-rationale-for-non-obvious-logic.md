---
name: pdfium/explain-rationale-for-non-obvious-logic
description: When commenting non-obvious logic, counter-intuitive conditions, or special-case exceptions, explain the underlying rationale ('why') rather than merely asserting what must be done
rubric: readability
severity: nit
---

**Rule.** When writing comments on non-obvious logic, counter-intuitive
conditions, or special-case exceptions (such as processing inactive, deleted, or
disabled items), explain the underlying rationale ('why') and mechanism rather
than merely asserting what the code must do.

**Why.** Merely restating a non-obvious requirement without explaining why can
confuse future maintainers and reviewers who expect inactive or deleted objects
to be skipped. Documenting the underlying mechanism prevents accidental
omissions and clarifies invariants.

## Examples

Bad:

```cpp
// Must include dirty page objects even if they are marked as inactive.
if (pPageObj->IsDirty()) {
  all_dirty_streams.insert(pPageObj->GetContentStream());
}
```

Good:

```cpp
// Must include dirty page objects even if they are marked as inactive.
// Otherwise an inactive object will not be detected that its stream needs
// to be removed as part of regeneration.
if (pPageObj->IsDirty()) {
  all_dirty_streams.insert(pPageObj->GetContentStream());
}
```
