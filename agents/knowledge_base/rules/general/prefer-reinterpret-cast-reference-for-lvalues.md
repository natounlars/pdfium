---
name: pdfium/prefer-reinterpret-cast-reference-for-lvalues
description: When reinterpreting an lvalue object as a layout-compatible type for in-place access or modification, cast directly to a reference rather than a pointer
rubric: readability
severity: nit
---

**Rule.** When reinterpreting a local lvalue object as another layout-compatible
struct or type for in-place access or modification, cast directly to a reference
(e.g., `reinterpret_cast<TargetType&>(obj)`) rather than taking the address and
casting to a pointer (`reinterpret_cast<TargetType*>(&obj)`). Avoid unnecessary
address-of operations and pointer dereferences when working directly with an
existing object.

**Why.** Casting an lvalue directly to a reference type avoids unnecessary
address-of (`&`) operators, intermediate pointer indirection, and pointer
dereferences (`->`), resulting in cleaner and more idiomatic C++ code.

## Examples

Bad:

```cpp
auto* bgra = reinterpret_cast<FX_BGRA_STRUCT<uint8_t>*>(&fill_argb);
bgra->alpha *= factor;
```

Good:

```cpp
auto& bgra = reinterpret_cast<FX_BGRA_STRUCT<uint8_t>&>(fill_argb);
bgra.alpha *= factor;
```
