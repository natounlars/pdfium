---
name: pdfium/core/capture-object-number-from-add-indirect-object
description: When adding objects with CPDF_IndirectObjectHolder::AddIndirectObject, capture the returned object number directly instead of calling GetObjNum
rubric: readability
severity: nit
---

**Rule.** When adding an indirect object with
CPDF_IndirectObjectHolder::AddIndirectObject(), use its return value to obtain
the assigned object number rather than calling GetObjNum() on the added object
pointer.

**Why.** CPDF_IndirectObjectHolder::AddIndirectObject() returns the newly
assigned uint32_t object number directly. Capturing its return value simplifies
the code by avoiding a redundant GetObjNum() call.

## Examples

Bad:

```cpp
dest()->AddIndirectObject(clone);
uint32_t new_obj_num = clone->GetObjNum();
```

Good:

```cpp
uint32_t new_obj_num = dest()->AddIndirectObject(clone);
```
