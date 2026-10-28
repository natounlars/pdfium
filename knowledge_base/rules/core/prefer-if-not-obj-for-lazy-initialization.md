---
name: pdfium/core/prefer-if-not-obj-for-lazy-initialization
description: When retrieving or lazily creating PDF objects, initialize missing instances using if (!obj) before performing validation or property accesses uniformly
rubric: readability
severity: should_fix
---

**Rule.** When retrieving or lazily creating a PDF object (such as CPDF_Stream,
CPDF_Dictionary, or CPDF_Array), populate missing instances using an `if (!obj)`
block. Perform subsequent validation, property accesses, or nested dictionary
lookups uniformly on the resulting object afterwards, rather than splitting
logic across `if (obj) { ... } else { ... }` branches or tracking temporary
variables.

**Why.** Using an early `if (!obj)` check flattens control flow, avoids
redundant `else` branches, and eliminates temporary variables. Executing
validation and property accesses on the canonical object ensures consistent
post-condition verification on all paths and prevents bugs where temporary
structures diverge from container objects.

## Examples

Bad:

```cpp
// Variant 1: Splitting stream creation and resource dictionary retrieval across branches
RetainPtr<CPDF_Stream> stream = pAPDict->GetMutableStreamFor(m_sAPType);
RetainPtr<CPDF_Dictionary> stream_dict;
if (stream) {
  stream_dict = stream->GetMutableDict();
  CHECK(stream_dict);
} else {
  stream_dict = m_pDocument->New<CPDF_Dictionary>();
  stream = m_pDocument->NewIndirect<CPDF_Stream>(stream_dict);
  pAPDict->SetNewFor<CPDF_Reference>(m_sAPType, m_pDocument,
                                     stream->GetObjNum());
}
RetainPtr<CPDF_Dictionary> pStreamResList =
    stream_dict->GetOrCreateDictFor("Resources");

// Variant 2: Splitting validation and dictionary creation across branches
RetainPtr<CPDF_Dictionary> font_resource_dict =
    resources_dict->GetMutableDictFor("Font");
if (font_resource_dict) {
  if (!ValidateFontResourceDict(font_resource_dict.Get())) {
    return false;
  }
} else {
  font_resource_dict = resources_dict->SetNewFor<CPDF_Dictionary>("Font");
}
```

Good:

```cpp
// Variant 1: Populate missing stream early, then access dictionary uniformly
RetainPtr<CPDF_Stream> stream = pAPDict->GetMutableStreamFor(m_sAPType);
if (!stream) {
  stream = m_pDocument->NewIndirect<CPDF_Stream>(
      m_pDocument->New<CPDF_Dictionary>());
  pAPDict->SetNewFor<CPDF_Reference>(m_sAPType, m_pDocument,
                                     stream->GetObjNum());
}
RetainPtr<CPDF_Dictionary> pStreamResList =
    stream->GetMutableDict()->GetOrCreateDictFor("Resources");

// Variant 2: Create missing dictionary early, then validate unconditionally
RetainPtr<CPDF_Dictionary> font_resource_dict =
    resources_dict->GetMutableDictFor("Font");
if (!font_resource_dict) {
  font_resource_dict = resources_dict->SetNewFor<CPDF_Dictionary>("Font");
}
if (!ValidateFontResourceDict(font_resource_dict.Get())) {
  return false;
}
```
