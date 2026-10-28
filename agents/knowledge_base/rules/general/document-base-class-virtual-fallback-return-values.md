---
name: pdfium/document-base-class-virtual-fallback-return-values
description: When a base class virtual method returns a fallback value or nullptr by default, document why and name the derived classes that override it.
rubric: readability
severity: nit
---

**Rule.** When a base class provides a virtual method implementation that
returns `nullptr`, `false`, `0`, or an empty/default fallback value, add a
comment explaining why the base implementation returns that default and
explicitly naming the derived class(es) expected to override it with actual
data.

**Why.** Default fallback return values in base class virtual methods are
ambiguous without context. Documenting why the base class returns a default or
null value and which subclasses override it clarifies class hierarchy design and
prevents confusion for readers.

## Examples

Bad:

```cpp
RetainPtr<CPDF_IccProfile> CPDF_ColorSpace::GetIccProfile() const {
  return nullptr;
}
```

Good:

```cpp
// Returns nullptr because only the CPDF_ICCBasedCS subclass supports ICC
// profiles. CPDF_ICCBasedCS overrides this method to return valid ICC profile
// data.
RetainPtr<CPDF_IccProfile> CPDF_ColorSpace::GetIccProfile() const {
  return nullptr;
}
```
