---
name: pdfium/prefer-enums-over-bools-for-mode-configuration
description: When declaring functions that configure options, modes, or implementation variants, use an enum class instead of a boolean flag parameter
rubric: readability
severity: should_fix
---

**Rule.** Use a scoped `enum class` (or named `enum`) instead of a `bool`
parameter when configuring options, operational modes, or selecting between
implementation variants (such as renderer or backend types). Reserve `bool`
parameters for simple property setters where the method name makes the boolean
meaning self-explanatory.

**Why.** Boolean flag parameters are ambiguous at call sites, do not clearly
distinguish non-default options from fallback modes, and cannot naturally scale
when additional variants or backends are introduced. Strongly typed enums make
call sites self-describing and allow extensible mode selection.

## Examples

Bad:

```cpp
// Bad: Boolean parameter is ambiguous at call sites and cannot support multiple backends.
static void SetDefaultRenderer(bool use_skia);
```

Good:

```cpp
// Good: Scoped enum makes options explicit, readable at call sites, and extensible.
enum class RendererType {
  kAgg = 0,
#if defined(_SKIA_SUPPORT_)
  kSkia = 1,
#endif
#if defined(_SKIA_SUPPORT_PATHS_)
  kSkiaPaths = 2,
#endif
  kDefault = kAgg,
};
static void SetDefaultRenderer(RendererType renderer_type);
```
