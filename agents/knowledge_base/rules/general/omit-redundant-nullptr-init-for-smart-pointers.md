---
name: pdfium/omit-redundant-nullptr-init-for-smart-pointers
description: When declaring smart pointers or handle variables (such as RetainPtr, std::unique_ptr, ScopedFPDF, or UnownedPtr), omit redundant '= nullptr' initializers and rely on default construction.
rubric: readability
severity: nit
---

**Rule.** Do not explicitly initialize smart pointer or handle variables and
class data members (such as `RetainPtr<T>`, `std::unique_ptr<T>`, `ScopedFPDF*`
wrappers, `UnownedPtr<T>`, or `ObservedPtr<T>`) with `= nullptr`, `{nullptr}`,
or `= {}`. Rely on default construction, which automatically initializes them to
null.

**Why.** Smart pointer and handle types have default constructors that
automatically initialize instances to null upon declaration. Explicitly writing
`= nullptr` or `{nullptr}` adds redundant boilerplate and visual noise without
altering initialization semantics.

## Examples

Bad:

```cpp
// Redundant explicit null initializations on declarations and members
RetainPtr<CPDF_Stream> stream = nullptr;
std::unique_ptr<CFX_DIBitmap> bitmap = nullptr;
RetainPtr<const CPDF_Object> pCSObj{nullptr};
UnownedPtr<CPDF_Document> doc = nullptr;
```

Good:

```cpp
// Rely on default construction to initialize to null
RetainPtr<CPDF_Stream> stream;
std::unique_ptr<CFX_DIBitmap> bitmap;
RetainPtr<const CPDF_Object> pCSObj;
UnownedPtr<CPDF_Document> doc;
```
