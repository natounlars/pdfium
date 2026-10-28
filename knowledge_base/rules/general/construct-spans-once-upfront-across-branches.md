---
name: pdfium/construct-spans-once-upfront-across-branches
description: When multiple execution branches consume a span constructed from pointer and length arguments, construct the span once upfront instead of duplicating UNSAFE_BUFFERS in each branch
rubric: design
severity: nit
---

**Rule.** When multiple execution branches in a function consume a span
constructed from input pointer and length parameters, construct the span once
into a local variable upfront (after parameter validation and early returns)
rather than redundantly re-creating the span inside each branch. Reusing a
single local span avoids repeating UNSAFE_BUFFERS(...) wrappers and duplicate //
SAFETY: comments across branches.

**Why.** Re-creating identical spans across multiple branches duplicates span
construction logic, scatters repetitive UNSAFE_BUFFERS(...) blocks and //
SAFETY: comments throughout the function, and increases maintenance overhead.
Constructing the span once upfront clarifies data flow and keeps downstream
branch logic safe and concise.

## Examples

Bad:

```cpp
void Concat(const T* pSrcData, size_t nSrcLen) {
  if (!pSrcData || nSrcLen == 0) {
    return;
  }
  if (!m_pData) {
    // SAFETY: required from caller.
    m_pData = StringData::Create(
        UNSAFE_BUFFERS(pdfium::make_span(pSrcData, nSrcLen)));
    return;
  }
  if (m_pData->CanOperateInPlace(m_pData->m_nDataLength + nSrcLen)) {
    // SAFETY: required from caller.
    m_pData->CopyContentsAt(
        m_pData->m_nDataLength,
        UNSAFE_BUFFERS(pdfium::make_span(pSrcData, nSrcLen)));
    m_pData->m_nDataLength += nSrcLen;
    return;
  }
}
```

Good:

```cpp
void Concat(const T* pSrcData, size_t nSrcLen) {
  if (!pSrcData || nSrcLen == 0) {
    return;
  }
  // SAFETY: Caller guarantees `pSrcData` points to at least `nSrcLen` elements.
  auto src_span = UNSAFE_BUFFERS(pdfium::make_span(pSrcData, nSrcLen));
  if (!m_pData) {
    m_pData = StringData::Create(src_span);
    return;
  }
  if (m_pData->CanOperateInPlace(m_pData->m_nDataLength + nSrcLen)) {
    m_pData->CopyContentsAt(m_pData->m_nDataLength, src_span);
    m_pData->m_nDataLength += nSrcLen;
    return;
  }
}
```
