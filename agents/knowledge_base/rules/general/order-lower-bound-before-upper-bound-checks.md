---
name: pdfium/order-lower-bound-before-upper-bound-checks
description: When checking whether an index, offset, or value falls outside or within bounds, test the lower bound before the upper bound.
rubric: readability
severity: nit
---

**Rule.** When performing bounds or range checks on an index, offset, or
coordinate against a range like `[0, size)` or `[min, max]`, evaluate the
lower-bound condition before the upper-bound condition (e.g. `val < 0 || val >=
size` or `val >= min && val <= max`).

**Why.** Checking the lower bound before the upper bound follows natural
mathematical interval ordering and codebase conventions, making boundary
conditions consistent and easier to verify at a glance.

## Examples

Bad:

```cpp
// Anti-pattern: Upper bound checked before lower bound
if (offset >= m_rowSize * m_height || offset < 0) {
  return false;
}

if (index < count && index >= 0) {
  return ptr;
}
```

Good:

```cpp
// Recommended: Lower bound checked before upper bound
if (offset < 0 || offset >= m_rowSize * m_height) {
  return false;
}

if (index >= 0 && index < count) {
  return ptr;
}
```
