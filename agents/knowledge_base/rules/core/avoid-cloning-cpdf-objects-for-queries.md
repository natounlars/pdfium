---
name: pdfium/core/avoid-cloning-cpdf-objects-for-queries
description: When querying properties or passing PDF objects like CPDF_Stream or CPDF_Dictionary to temporary wrappers, pass existing RetainPtr handles directly instead of calling Clone()
rubric: safety
severity: should_fix
---

**Rule.** Do not call Clone() on PDF objects (such as CPDF_Stream,
CPDF_Dictionary, CPDF_Array, or CPDF_Object) merely to satisfy parameter types,
constness, or temporary query wrappers. Obtain and pass the existing object's
RetainPtr directly (adjusting signatures or getters if necessary) to avoid
unnecessary deep copying and heap allocations.

**Why.** CPDF_Object::Clone() creates an expensive deep copy of the entire
underlying PDF object hierarchy, including dictionaries, arrays, streams, and
data buffers. Calling Clone() for read-only access or temporary inspection
wastes memory, increases heap allocation churn, and degrades performance.

## Examples

Bad:

```cpp
RetainPtr<const CPDF_Stream> pMaskStream = pImageDict->GetStreamFor("SMask");
if (!pMaskStream) {
  pMaskStream = pImageDict->GetStreamFor("Mask");
}
// Bad: unnecessary deep clone to satisfy parameter type for property query.
auto pMask =
    pdfium::MakeRetain<CPDF_Image>(pDoc, ToStream(pMaskStream->Clone()));
int width = pMask->GetPixelWidth();
```

Good:

```cpp
RetainPtr<CPDF_Stream> pMaskStream = pImageDict->GetMutableStreamFor("SMask");
if (!pMaskStream) {
  pMaskStream = pImageDict->GetMutableStreamFor("Mask");
}
// Good: pass the existing RetainPtr directly without cloning.
auto pMask = pdfium::MakeRetain<CPDF_Image>(pDoc, std::move(pMaskStream));
int width = pMask->GetPixelWidth();
```
