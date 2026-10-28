---
name: pdfium/assign-boolean-literal-in-guarded-branch
description: When assigning a boolean variable or member inside a branch guarded by that boolean condition, assign literal true or false directly rather than the variable
rubric: readability
severity: should_fix
---

**Rule.** When assigning a boolean member field or variable inside a branch
already guarded by that boolean condition (such as `if (!flag)` or `if (flag)`),
assign the boolean literal (`false` or `true`) directly rather than re-assigning
the condition variable.

**Why.** Assigning an explicit boolean literal (`false` or `true`) clearly
conveys the intended constant state and avoids implying to readers that the
assigned value could vary dynamically within a branch where its value is already
determined.

## Examples

Bad:

```cpp
if (!bPopup) {
  this_observed->m_bPopup = bPopup;
  return Move(this_observed->m_rcOldWindow, true, true);
}
```

Good:

```cpp
if (!bPopup) {
  this_observed->m_bPopup = false;
  return Move(this_observed->m_rcOldWindow, true, true);
}
```
