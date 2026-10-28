---
name: pdfium/pass-raw-pointer-to-contains-for-pointer-containers
description: When checking if an associative container of raw pointers contains a smart pointer via pdfium::Contains, pass .Get() to enable logarithmic find lookup
rubric: safety
severity: nit
---

**Rule.** When using pdfium::Contains() to check whether an associative
container of raw pointers (such as std::set<const T*>, std::set<T*>, or
std::unordered_set<T*>) contains a smart pointer (such as RetainPtr<T>,
UnownedPtr<T>, or std::unique_ptr<T>), explicitly pass .Get() or .get(). This
allows pdfium::Contains() to invoke member .contains() or .find() instead of
falling back to a linear search.

**Why.** pdfium::Contains() checks for a member .contains() or .find() method
before falling back to std::ranges::find(). Because standard associative
containers of raw pointers use non-transparent comparators, passing a smart
pointer directly fails the member lookup expression and silently triggers an
O(N) linear search instead of an O(log N) or O(1) container lookup.

## Examples

Bad:

```cpp
// pVisited is std::set<const CPDF_Dictionary*>*
// pDict is RetainPtr<CPDF_Dictionary>
if (pDict && !pdfium::Contains(*pVisited, pDict)) {
  pVisited->insert(pDict.Get());
  // ...
}
```

Good:

```cpp
// pVisited is std::set<const CPDF_Dictionary*>*
// pDict is RetainPtr<CPDF_Dictionary>
if (pDict && !pdfium::Contains(*pVisited, pDict.Get())) {
  pVisited->insert(pDict.Get());
  // ...
}
```
