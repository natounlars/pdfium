---
name: pdfium/core/call-cpdf-object-getdirect-unconditionally
description: When dereferencing potentially indirect PDF objects, call CPDF_Object::GetDirect() or GetMutableDirect() unconditionally instead of guarding with IsReference()
rubric: readability
severity: nit
---

**Rule.** When resolving potentially indirect PDF objects, call
CPDF_Object::GetDirect() (or GetMutableDirect()) unconditionally rather than
checking obj->IsReference() beforehand. Do not wrap GetDirect() calls in
redundant IsReference() checks.

**Why.** CPDF_Object::GetDirect() and GetMutableDirect() are polymorphic: for
direct objects they return the object itself (this), and for CPDF_Reference
objects they dereference and return the target object (or nullptr if invalid).
Guarding the call with if (obj->IsReference()) is redundant and adds unnecessary
conditional branching.

## Examples

Bad:

```cpp
// Bad: Redundantly checking IsReference() before calling GetDirect().
if (attr_obj->IsReference()) {
  attr_obj = attr_obj->GetDirect();
}
if (!attr_obj) {
  return -1;
}
```

Good:

```cpp
// Good: Calling GetDirect() unconditionally.
attr_obj = attr_obj->GetDirect();
if (!attr_obj) {
  return -1;
}
```
