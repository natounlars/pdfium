---
name: pdfium/prefer-cpdf-dictionary-and-array-typed-getters
description: When reading values or direct objects from CPDF_Dictionary or CPDF_Array, use typed accessors or GetDirectObject helpers instead of manual GetObject, null, reference, or type checks
rubric: readability
severity: should_fix
---

**Rule.** When retrieving typed values (such as names, strings, integers,
floats, booleans, or nested dictionaries/arrays) or direct objects from a
CPDF_Dictionary or CPDF_Array, use built-in typed container accessors (such as
GetNameFor(), GetByteStringFor()/GetByteStringAt(),
GetUnicodeTextFor()/GetUnicodeTextAt(), GetIntegerFor()/GetIntegerAt(),
GetFloatFor()/GetFloatAt(), GetBooleanFor()/GetBooleanAt(),
GetDictFor()/GetDictAt(), GetArrayFor()/GetArrayAt(),
GetStreamFor()/GetStreamAt(), GetRectFor(), GetMatrixFor()) or direct object
helpers (GetDirectObjectFor()/GetDirectObjectAt()). Avoid retrieving generic
CPDF_Object pointers via GetObjectFor() or GetObjectAt() and performing manual
null checks, indirect reference resolution (IsReference()/GetDirect()), or
manual type checks and downcasts (IsName(), AsName(), IsDictionary(),
AsDictionary(), IsNumber(), AsString(), etc.).

**Why.** In CPDF_Dictionary and CPDF_Array, typed accessors and GetDirectObject*
helpers automatically handle null-checking, resolve indirect CPDF_Reference
objects safely, and perform type verification in a single call, returning safe
fallback values (such as empty strings or nullptr) on type mismatches or missing
keys. In addition, CPDF_Array guarantees that all in-bounds elements (index <
size()) are non-null. Manually retrieving generic CPDF_Object pointers followed
by custom null checks, IsReference()/GetDirect() dereferencing, or Is*()/As*()
casts introduces verbose boilerplate and bypasses standard container APIs.

## Examples

Bad:

```cpp
// Bad: Manual object retrieval and type checks for CPDF_Dictionary entry
RetainPtr<const CPDF_Object> subtype = stream_dict->GetObjectFor("Subtype");
if (!subtype || !subtype->IsName()) {
  return WideString();
}
ByteString subtype_name = subtype->GetString();

// Bad: Manual null check, reference resolution, and downcasting for CPDF_Array element
RetainPtr<const CPDF_Object> obj = pDecoders->GetObjectAt(i);
if (obj && obj->IsReference()) {
  obj = obj->GetDirect();
}
if (obj && obj->IsDictionary()) {
  ProcessDict(obj->AsDictionary());
}
```

Good:

```cpp
// Good: Direct retrieval via typed helper accessor on CPDF_Dictionary
ByteString subtype_name = stream_dict->GetNameFor("Subtype");
if (subtype_name.IsEmpty()) {
  return WideString();
}

// Good: Direct retrieval via CPDF_Array typed helper or direct object helper
RetainPtr<const CPDF_Dictionary> obj_dict = pDecoders->GetDictAt(i);
if (obj_dict) {
  ProcessDict(obj_dict);
}
```
