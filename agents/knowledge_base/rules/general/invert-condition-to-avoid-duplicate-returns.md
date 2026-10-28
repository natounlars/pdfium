---
name: pdfium/invert-condition-to-avoid-duplicate-returns
description: When an early branch and the fallthrough path return the same value, invert the condition to guard the intermediate action and unify the return
rubric: readability
severity: nit
---

**Rule.** Avoid duplicating return statements when an early conditional branch
and the subsequent fallthrough path return the exact same value. Invert the
condition to guard the intermediate action or side-effect, and return the common
value once unconditionally at the end of the function or block.

**Why.** Returning the same value or expression from both an early branch and
the trailing fallthrough path creates redundant exit points and repeats return
logic. Inverting the condition makes the intermediate action cleanly conditional
and leaves a single unified return point.

## Examples

Bad:

```cpp
if (pBuffer.size() < table_data.size()) {
  return pdfium::checked_cast<uint32_t>(table_data.size());
}
fxcrt::spancpy(pBuffer, table_data);
return pdfium::checked_cast<uint32_t>(table_data.size());
```

Good:

```cpp
if (pBuffer.size() >= table_data.size()) {
  fxcrt::spancpy(pBuffer, table_data);
}
return pdfium::checked_cast<uint32_t>(table_data.size());
```
