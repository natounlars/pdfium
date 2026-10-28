---
name: pdfium/pass-non-owning-ref-counted-as-raw-pointer
description: When passing non-owning ref-counted objects as function parameters, use raw pointers (const T* or T*) rather than const RetainPtr<T>& references
rubric: readability
severity: nit
---

**Rule.** When a function or method inspects a ref-counted object without taking
or modifying ownership, declare the parameter as a raw pointer (`const T*` or
`T*`, or `const T&`/`T&`) rather than passing a smart pointer by const reference
(`const RetainPtr<T>&` or `const scoped_refptr<T>&`). Accept smart pointers by
value only when the function takes or retains a reference.

**Why.** Passing `const RetainPtr<T>&` couples callee signatures to a specific
smart-pointer storage model and unnecessarily restricts callers holding raw
pointers or derived types. Raw pointers clearly communicate that the function
does not participate in ownership or reference counting.

## Examples

Bad:

```cpp
bool IsMatchingStream(const RetainPtr<const CPDF_Object>& obj,
                      size_t min_size,
                      size_t max_size) {
  if (!obj || !obj->IsStream()) {
    return false;
  }
  return obj->GetRawStreamSize() >= min_size;
}
```

Good:

```cpp
bool IsMatchingStream(const CPDF_Object* obj,
                      size_t min_size,
                      size_t max_size) {
  const CPDF_Stream* stream = ToStream(obj);
  if (!stream) {
    return false;
  }
  return stream->GetRawStreamSize() >= min_size;
}
```
