---
name: pdfium/use-unowned-ptr-instead-of-raw-ptr
description: When declaring non-owning pointer member variables or structs in PDFium, use UnownedPtr<T> instead of referencing raw_ptr<T> directly
rubric: readability
severity: should_fix
---

**Rule.** Use `UnownedPtr<T>` rather than `raw_ptr<T>` directly when storing
non-owning pointers in classes, structs, or containers in PDFium. Direct
references to `raw_ptr<T>` should be avoided outside of core pointer abstraction
definitions in `core/fxcrt/`.

**Why.** `UnownedPtr<T>` is PDFium's project-wide smart pointer abstraction for
non-owning references, providing default null initialization and mapping to
PartitionAlloc's `raw_ptr<T>` with dangling pointer detection when enabled.
Using `UnownedPtr<T>` ensures consistent pointer abstraction and build
configuration support across PDFium.

## Examples

Bad:

```cpp
struct ParamsAndObject {
  RetainPtr<CPDF_Dictionary> params;
  raw_ptr<CPDF_PageObject> page_obj;
};
```

Good:

```cpp
struct ParamsAndObject {
  RetainPtr<CPDF_Dictionary> params;
  UnownedPtr<CPDF_PageObject> page_obj;
};
```
