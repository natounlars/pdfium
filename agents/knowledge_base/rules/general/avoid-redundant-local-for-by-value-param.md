---
name: pdfium/avoid-redundant-local-for-by-value-param
description: When a function receives a parameter or smart pointer by value, reuse the parameter directly instead of creating a redundant local variable
rubric: readability
severity: nit
---

**Rule.** When a function receives an object or smart pointer (such as
RetainPtr<T> or std::unique_ptr<T>) by value, mutate and reuse the parameter
variable directly rather than creating a redundant local variable to alias or
move it. Pass-by-value parameters are already local, owned instances within the
function's scope.

**Why.** Pass-by-value parameters already provide an owned, independent instance
within the function scope. Creating an extra local variable to move or alias the
parameter adds unnecessary code clutter and redundant move or copy operations.

## Examples

Bad:

```cpp
RetainPtr<CPDF_Object> GetResourceObject(RetainPtr<CPDF_Dictionary> dict) {
  RetainPtr<CPDF_Dictionary> dict_to_check = std::move(dict);
  while (dict_to_check) {
    RetainPtr<CPDF_Object> obj = dict_to_check->GetDirectObjectFor("Resources");
    if (obj) {
      return obj;
    }
    dict_to_check = dict_to_check->GetDictFor("Parent");
  }
  return nullptr;
}
```

Good:

```cpp
RetainPtr<CPDF_Object> GetResourceObject(RetainPtr<CPDF_Dictionary> dict) {
  while (dict) {
    RetainPtr<CPDF_Object> obj = dict->GetDirectObjectFor("Resources");
    if (obj) {
      return obj;
    }
    dict = dict->GetDictFor("Parent");
  }
  return nullptr;
}
```
