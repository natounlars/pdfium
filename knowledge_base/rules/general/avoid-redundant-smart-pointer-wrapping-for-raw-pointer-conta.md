---
name: pdfium/avoid-redundant-smart-pointer-wrapping-for-raw-pointer-conta
description: When inserting into or accessing containers whose keys or values are raw pointers, pass pointers directly instead of wrapping them in pdfium::WrapUnowned
rubric: readability
severity: should_fix
---

**Rule.** Do not wrap raw pointer arguments in smart-pointer wrappers such as
pdfium::WrapUnowned() or pdfium::WrapRetain() when inserting into, looking up,
or modifying containers whose key or element type remains a raw pointer (T*).
Pass the raw pointer directly without wrapping.

**Why.** Wrapping a raw pointer in a smart-pointer wrapper like
pdfium::WrapUnowned() when accessing an unmigrated container whose key or value
type is a raw pointer is redundant because the wrapper is immediately converted
back to a raw pointer. It adds unnecessary syntactic noise and misleadingly
implies the container has been migrated.

## Examples

Bad:

```cpp
std::map<CPDF_Font*, ObservedPtr<CPDF_Type3Cache>> type3_face_map_;
// ...
type3_face_map_[pdfium::WrapUnowned(font)].Reset(cache.Get());
```

Good:

```cpp
std::map<CPDF_Font*, ObservedPtr<CPDF_Type3Cache>> type3_face_map_;
// ...
type3_face_map_[font].Reset(cache.Get());
```
