---
name: pdfium/avoid-redundant-guards-around-identity-operations
description: When accumulating values with bitwise OR, addition, or pure helpers, avoid redundant non-zero conditional checks if zero inputs naturally no-op
rubric: readability
severity: nit
---

**Rule.** Do not add redundant conditional checks (such as if (val != 0) or if
(mask)) around identity operations, accumulators (e.g. |=, +=), or pure helper
invocations when zero or default inputs naturally produce an identity result and
no-op. Apply the operation or helper unconditionally instead.

**Why.** Guarding identity operations with conditional checks adds unnecessary
branching complexity, increases code indentation, and obscures data flow when
passing zero or default values already produces no change.

## Examples

Bad:

```cpp
if (font_info.os2_codepage_mask != 0) {
  charset |= SkiaGetFaceCharset(font_info.os2_codepage_mask);
}
```

Good:

```cpp
charset |= SkiaGetFaceCharset(font_info.os2_codepage_mask);
```
