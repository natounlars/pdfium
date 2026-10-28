---
name: pdfium/assert-valid-index-or-sentinel-precondition
description: When accepting signed integers representing non-negative indices alongside negative sentinel values, validate with CHECK or DCHECK that inputs are non-negative or match the sentinel
rubric: correctness
severity: should_fix
---

**Rule.** When a function accepts a signed integer parameter that represents a
non-negative index or count alongside specific negative sentinel values (such as
-1 or kNoContentStream), validate with CHECK or DCHECK that the argument is
either non-negative or equal to an expected sentinel value before performing
index calculations, offsets, or lookups. Do not assume non-sentinel values are
non-negative without validation.

**Why.** Allowing unexpected negative values (such as -2) to bypass sentinel
checks causes them to fall through into subsequent index arithmetic (e.g. stream
- 1) or container lookups, leading to out-of-bounds memory access, underflow, or
corrupted calculations.

## Examples

Bad:

```cpp
CFX_Matrix CPDF_PageObjectHolder::GetCTMAtBeginningOfStream(int32_t stream) {
  if (stream == 0 || m_AllCTMs.empty()) {
    return CFX_Matrix();
  }
  if (stream == CPDF_PageObject::kNoContentStream) {
    return m_AllCTMs.rbegin()->second;
  }
  // Unexpected negative values (e.g. -2) fall through into index arithmetic.
  return GetCTMAtEndOfStream(stream - 1);
}
```

Good:

```cpp
CFX_Matrix CPDF_PageObjectHolder::GetCTMAtBeginningOfStream(int32_t stream) {
  CHECK(stream >= 0 || stream == CPDF_PageObject::kNoContentStream);

  if (stream == 0 || m_AllCTMs.empty()) {
    return CFX_Matrix();
  }
  if (stream == CPDF_PageObject::kNoContentStream) {
    return m_AllCTMs.rbegin()->second;
  }
  return GetCTMAtEndOfStream(stream - 1);
}
```
