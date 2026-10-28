---
name: pdfium/prefer-descriptive-names-over-generic-value-identifiers
description: When naming local variables, dictionary lookups, return values, or boolean flags, use descriptive names reflecting semantic roles rather than generic identifiers like val, obj, temp, or flag
rubric: readability
severity: nit
---

**Rule.** Use descriptive variable names that reflect the semantic role of the
value (such as `proto` when retrieving a prototype object), the specific
condition being tracked (such as `first_undo` for boolean flags), or the
functional role of an accumulator or return value (such as `result` rather than
raw type/representation names like `bits` or `val`). Avoid generic,
uninformative names like `val`, `value`, `obj`, `pObj`, `data`, `item`, `temp`,
`tmp`, `first`, or `flag`.

Additionally:
- When retrieving values, objects, or child elements from a dictionary or container via methods like `GetObjectFor()`, name the receiving variable after the dictionary key or semantic property (e.g., `subtype` for `"Subtype"`, `font_dict` for `"Font"`) rather than `object` or `pObj`.
- When dealing with intermediate or temporary values, choose a name reflecting its specific role or eliminate unnecessary temporaries entirely by reordering operations to assign or mutate the target directly.

**Why.** Generic names like `val`, `obj`, `temp`, or `bits` obscure what data is
being inspected or manipulated, creating ambiguity when sibling variables share
the same type or when values flow across branches and helper calls. Naming
variables after their semantic role, dictionary key, or tracked state makes code
self-documenting, simplifies control flow, and clarifies data intent.

## Examples

Bad:

```cpp
// Generic container/dictionary value name:
RetainPtr<const CPDF_Object> object = stream_dict->GetObjectFor("Subtype");

// Generic value identifier and boolean flag:
v8::Local<v8::Value> val = pObj->GetPrototype();
bool first = true;

// Generic representation name for return accumulator:
uint32_t bits = state_[next_index_++];
bits ^= (bits >> 11);
return bits;
```

Good:

```cpp
// Named after dictionary key:
RetainPtr<const CPDF_Object> subtype = stream_dict->GetObjectFor("Subtype");

// Descriptive semantic role and flag:
v8::Local<v8::Value> proto = pObj->GetPrototype();
bool first_undo = true;

// Named after semantic function role:
uint32_t result = state_[next_index_++];
result ^= (result >> 11);
return result;
```
