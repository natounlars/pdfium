---
name: pdfium/avoid-redundant-assertions-after-guard-branches
description: When handling conditions or edge cases with an early return or guard branch, avoid adding redundant CHECK or DCHECK assertions for already guaranteed conditions
rubric: readability
severity: nit
---

**Rule.** Do not add redundant assertions (`CHECK`, `DCHECK`, or `ASSERT`) for
conditions that are already checked and handled by an immediately preceding
early return or guard branch. Rely on the control-flow guarantee established by
the early exit or guard instead of repeating the check in an assertion.

**Why.** Assertions placed immediately after an early return or guard branch
that already handles the identical condition are redundant dead code; they add
visual clutter and maintenance overhead without providing additional safety or
diagnostic benefit.

## Examples

Bad:

```cpp
if (buffer.empty()) {
  return true;
}
DCHECK(!buffer.empty());
ProcessBuffer(buffer);

if (font_span.empty() || GetPlateWidth() <= 0) {
  return 0;
}
CHECK(!font_span.empty());
```

Good:

```cpp
if (buffer.empty()) {
  return true;
}
ProcessBuffer(buffer);

if (font_span.empty() || GetPlateWidth() <= 0) {
  return 0;
}
```
