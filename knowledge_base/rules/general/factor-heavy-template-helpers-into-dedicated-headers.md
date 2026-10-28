---
name: pdfium/factor-heavy-template-helpers-into-dedicated-headers
description: When a template helper depends on heavy headers unsuitable for core headers, place it in a dedicated header instead of explicit instantiations in source files
rubric: design
severity: should_fix
---

**Rule.** When an inline template helper requires heavy or specialized headers
that should not be included in a ubiquitous or core header, factor the helper
into its own dedicated header. Do not declare the template in a ubiquitous
header and hide its implementation in a .cc/.cpp file using manual explicit
template instantiations.

**Why.** Hiding template definitions in .cc files with explicit instantiations
is fragile, prevents compiler inlining, and requires maintaining an exhaustive
list of instantiated type combinations. Factoring the template into a dedicated
header keeps core lightweight while allowing callers to include the helper and
instantiate it naturally for any valid types.

## Examples

Bad:

```cpp
// In core/fxcrt/fx_memory.h:
template <typename T, typename U>
size_t Fx2DSizeOrDie(T w, U h);

// In core/fxcrt/fx_memory.cpp (to avoid including fx_safe_types.h in fx_memory.h):
template <typename T, typename U>
size_t Fx2DSizeOrDie(T w, U h) {
  FX_SAFE_SIZE_T safe_size = w;
  safe_size *= h;
  return safe_size.ValueOrDie();
}
template size_t Fx2DSizeOrDie<size_t, int>(size_t, int);
template size_t Fx2DSizeOrDie<int, size_t>(int, size_t);
template size_t Fx2DSizeOrDie<int, int>(int, int);
```

Good:

```cpp
// In dedicated core/fxcrt/fx_2d_size.h:
#include "core/fxcrt/fx_safe_types.h"

template <typename T, typename U>
size_t Fx2DSizeOrDie(const T& w, const U& h) {
  FX_SAFE_SIZE_T safe_size = w;
  safe_size *= h;
  return safe_size.ValueOrDie();
}
```
