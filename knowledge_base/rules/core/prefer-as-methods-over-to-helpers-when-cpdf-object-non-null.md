---
name: pdfium/core/prefer-as-methods-over-to-helpers-when-cpdf-object-non-null
description: When downcasting a CPDF_Object known or verified to be non-null, call member As<Type>() or AsMutable<Type>() methods directly instead of null-checking To<Type>() helpers
rubric: readability
severity: should_fix
---

**Rule.** When downcasting a `CPDF_Object` (or derived pointer/`RetainPtr`) that
is already known or verified to be non-null, invoke member downcasting methods
(`obj->As<Type>()` or `obj->AsMutable<Type>()`, such as `AsStream()`,
`AsDictionary()`, or `AsArray()`) directly. Do not use null-safe `To<Type>(obj)`
free helper functions (such as `ToStream()`, `ToDictionary()`, `ToArray()`) when
non-nullness is already established; reserve `To<Type>()` helpers for cases
where the object pointer may be null.

**Why.** `To<Type>(obj)` helpers are null-safe wrappers that check `obj ?
obj->As<Type>() : nullptr`, and overloads accepting `RetainPtr` create temporary
smart-pointer copies. When non-nullness has already been validated or is
guaranteed by surrounding invariants, calling free `To<Type>()` helpers performs
redundant null checks, introduces unnecessary `RetainPtr` ref-counting churn,
and obscures established non-null preconditions.

## Examples

Bad:

```cpp
// Redundant null checks and RetainPtr churn when object is already checked non-null:
RetainPtr<CPDF_Object> obj = GetMutableDirectObjectAt(index);
if (!obj) {
  return nullptr;
}
RetainPtr<CPDF_Dictionary> dict = ToDictionary(obj);
if (dict) {
  return dict;
}

// Redundant ToStream / ToDictionary helpers on verified non-null pointer:
RetainPtr<CPDF_Object> direct = pDict->GetMutableDirectObjectFor(key);
if (!direct) {
  return nullptr;
}
RetainPtr<CPDF_Stream> stream = ToStream(direct);
CPDF_Dictionary* child_dict = ToDictionary(direct.Get());
```

Good:

```cpp
// Call AsMutableDictionary() directly when non-nullness is already verified:
RetainPtr<CPDF_Object> obj = GetMutableDirectObjectAt(index);
if (!obj) {
  return nullptr;
}
CPDF_Dictionary* dict = obj->AsMutableDictionary();
if (dict) {
  return pdfium::WrapRetain(dict);
}

// Direct AsMutable* calls avoid redundant null checks and smart pointer churn:
RetainPtr<CPDF_Object> direct = pDict->GetMutableDirectObjectFor(key);
if (!direct) {
  return nullptr;
}
RetainPtr<CPDF_Stream> stream(direct->AsMutableStream());
CPDF_Dictionary* child_dict = direct->AsMutableDictionary();
```
