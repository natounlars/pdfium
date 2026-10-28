---
name: pdfium/core/prefix-unnamespaced-global-helpers-with-fx
description: When declaring global non-member helper functions, prefix them with Fx or place them inside namespace pdfium to prevent global symbol collisions
rubric: readability
severity: should_fix
---

**Rule.** When declaring non-member helper functions at global scope, prefix
them with `Fx` (or `FX_` for macros) or place them inside `namespace pdfium`
rather than using generic, un-namespaced names. Place file-local helpers in
`.cc` files inside an unnamed namespace.

**Why.** Un-namespaced global functions with generic names pollute the global
namespace and risk symbol collisions across translation units and embedding
projects. Prefixing with `Fx` or scoping under `namespace pdfium` maintains
clear project boundaries and prevents ambiguous symbol lookup.

## Examples

Bad:

```cpp
// Bad: Generic helper in global scope risks symbol collisions
// core/fxcrt/fx_memory.h
size_t Get2DSizeOrDie(size_t w, size_t h);

template <typename T>
inline T AlignToBoundary(T size);
```

Good:

```cpp
// Good 1: Subsystem prefix for global helper
// core/fxcrt/fx_memory.h
size_t Fx2DSizeOrDie(size_t w, size_t h);

template <typename T>
inline T FxAlignToBoundary(T size);

// Good 2: Or wrap in namespace pdfium
namespace pdfium {
size_t Get2DSizeOrDie(size_t w, size_t h);
}  // namespace pdfium
```
