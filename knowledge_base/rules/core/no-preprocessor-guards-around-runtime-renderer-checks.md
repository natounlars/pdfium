---
name: pdfium/core/no-preprocessor-guards-around-runtime-renderer-checks
description: When branching on renderer selection with runtime query helpers like UseSkiaRenderer(), call them unconditionally with regular if statements instead of preprocessor guards
rubric: readability
severity: nit
---

**Rule.** Do not wrap runtime renderer or feature check functions (such as
CFX_GEModule::Get()->UseSkiaRenderer() or
CFX_DefaultRenderDevice::SkiaIsDefaultRenderer()) in compile-time preprocessor
guards (e.g. #if defined(PDF_ENABLE_SKIA) or #if defined(_SKIA_SUPPORT_)). Use
unconditional C++ if statements with the runtime check directly.

**Why.** Runtime renderer query helpers are declared and defined unconditionally
across all build configurations (returning false when unsupported or
unselected). Wrapping them in compile-time preprocessor directives is redundant,
creates unnecessary #if clutter, and defeats the purpose of runtime selection.

## Examples

Bad:

```cpp
#if defined(PDF_ENABLE_SKIA)
if (CFX_GEModule::Get()->UseSkiaRenderer()) {
  return "df9fe67555b7ceb59c99036e8d2c1c76";
}
#endif
```

Good:

```cpp
if (CFX_GEModule::Get()->UseSkiaRenderer()) {
  return "df9fe67555b7ceb59c99036e8d2c1c76";
}
```
