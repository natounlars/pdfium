---
name: pdfium/encapsulate-derived-state-in-setters
description: When setting object properties that require derived state or cache updates, encapsulate those calculations inside the object's setter methods rather than external callers or parsers
rubric: design
severity: should_fix
---

**Rule.** Encapsulate derived state calculations, cache invalidations, and
internal property initialization inside the object's own class methods (such as
setters or constructors). Do not perform external post-mutation calculations in
parsers or callers after setting an object property.

**Why.** Computing derived state directly inside an object's setters ensures
internal invariants remain consistent across all creation and mutation sites,
prevents duplicated bookkeeping logic, and avoids bloating parser or caller
classes with object-internal logic.

## Examples

Bad:

```cpp
// In CPDF_StreamContentParser:
pImageObj->SetImage(pImage);
AddImageMaskSize(pImageObj.get(), pImage);
```

Good:

```cpp
// In CPDF_ImageObject::SetImage:
void CPDF_ImageObject::SetImage(RetainPtr<CPDF_Image> pImage) {
  MaybePurgeCache();
  m_pImage = std::move(pImage);
  StoreImageMaskSize();
}
```
