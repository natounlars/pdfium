---
name: pdfium/assert-null-global-pointer-before-initialization
description: In global singleton lifecycle functions like InitializeGlobals(), assert via CHECK(!g_ptr) that global pointers are null before allocating, and reset them in DestroyGlobals()
rubric: correctness
severity: should_fix
---

**Rule.** When implementing global singleton or module lifecycle initialization
functions (such as `InitializeGlobals()`, `InitGlobals()`, or
`InitializeModule()`), assert that the static or global instance pointer is null
using `CHECK(!g_ptr)` before allocating or initializing a new instance. In
corresponding teardown routines (such as `DestroyGlobals()` or
`CleanUpGlobals()`), release or delete the instance and explicitly reset the
global pointer back to `nullptr` (e.g., `g_ptr = nullptr;`).

**Why.** Allocating global singletons without verifying that the pointer is null
risks silent double-initialization, state corruption, and memory leaks if
initialization lifecycle methods are called out of order or multiple times.
Asserting `!g_ptr` ensures duplicate initialization fails fast, and resetting
pointers to `nullptr` on destruction ensures clean teardown and allows safe
re-initialization.

## Examples

Bad:

```cpp
void CFX_Timer::InitializeGlobals() {
  g_pwl_timer_map = new TimerMap();
}

void CFX_Timer::DestroyGlobals() {
  delete g_pwl_timer_map;
}

void BmpProgressiveDecoder::InitializeGlobals() {
  g_bmp_decoder = new BmpProgressiveDecoder();
}
```

Good:

```cpp
void CFX_Timer::InitializeGlobals() {
  CHECK(!g_pwl_timer_map);
  g_pwl_timer_map = new TimerMap();
}

void CFX_Timer::DestroyGlobals() {
  delete g_pwl_timer_map;
  g_pwl_timer_map = nullptr;
}

void BmpProgressiveDecoder::InitializeGlobals() {
  CHECK(!g_bmp_decoder);
  g_bmp_decoder = new BmpProgressiveDecoder();
}
```
