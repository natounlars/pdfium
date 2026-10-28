---
name: pdfium/core/assert-document-consistency-when-delegating
description: When delegating operations from a document-scoped container or cache to a child object helper, assert that their associated CPDF_Document pointers match
rubric: correctness
severity: should_fix
---

**Rule.** When refactoring or delegating operations from a document-scoped cache
or wrapper to a child object helper (such as CPDF_Image) that retrieves its
CPDF_Document internally, assert with DCHECK_EQ that the container's stored
document pointer matches the child object's associated document context.

**Why.** In core/fpdfapi, document-scoped caches and wrapper classes often hold
both a CPDF_Document and child data objects. Asserting pointer agreement before
delegating prevents silent cross-document or stale pointer mismatches when
context lookup shifts to the child object.

## Examples

Bad:

```cpp
m_pCurBitmap = m_pImage->CreateNewDIB();
```

Good:

```cpp
DCHECK_EQ(m_pDocument.Get(), m_pImage->GetDocument());
m_pCurBitmap = m_pImage->CreateNewDIB();
```
