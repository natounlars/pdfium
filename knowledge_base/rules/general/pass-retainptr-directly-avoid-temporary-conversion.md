---
name: pdfium/pass-retainptr-directly-avoid-temporary-conversion
description: When passing a RetainPtr to functions or containers expecting RetainPtr<const T> or a base type, pass it directly instead of constructing a temporary via .Get()
rubric: readability
severity: nit
---

**Rule.** Do not explicitly construct a temporary RetainPtr<const T> or
RetainPtr<Base> by calling .Get() when passing a RetainPtr<T> to functions,
algorithms, or containers expecting a compatible RetainPtr. Pass the existing
smart pointer directly and rely on RetainPtr's converting constructors.

**Why.** RetainPtr provides templated converting copy and move constructors for
compatible pointee types, including const qualification and inheritance
conversions. Manually extracting the raw pointer with .Get() to construct an
explicit temporary RetainPtr adds redundant boilerplate and obscures implicit
converting constructor support.

## Examples

Bad:

```cpp
// Redundant temporary RetainPtr constructed via .Get()
bool prune_field = pdfium::Contains(
    widget_annots, RetainPtr<const CPDF_Dictionary>(field.Get()));
```

Good:

```cpp
// Pass the existing RetainPtr directly; converts implicitly
bool prune_field = pdfium::Contains(widget_annots, field);
```
