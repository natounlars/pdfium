---
name: pdfium/prefer-class-interfaces-over-c-function-pointers
description: When implementing factory, delegate, or testing hook callbacks in C++, prefer class interfaces, delegate objects, or scoped helpers over raw C-style function pointers
rubric: readability
severity: should_fix
---

**Rule.** Do not use raw C-style function pointers (`ReturnType (*)(Args...)`)
or function pointer type aliases for factory, delegate, or hook callbacks in C++
code. Prefer class interfaces, delegate objects, or scoped test helper classes
(such as `Scoped*ForTesting`) that encapsulate state and lifetime cleanly.

**Why.** Raw C-style function pointers are unidiomatic in modern C++, cannot
encapsulate instance state or lifetime management, and complicate mocking and
test isolation. Class interfaces and scoped helper utilities provide cleaner
encapsulation, RAII state reset, and better test isolation.

## Examples

Bad:

```cpp
// Raw function pointer alias used for factory or testing callback:
using ProgressiveRenderDeviceFactory =
    std::unique_ptr<CFX_RenderDevice> (*)(RetainPtr<CFX_DIBitmap>, bool);

int StartProgressiveRenderWithDeviceFactory(
    FPDF_BITMAP bitmap,
    ProgressiveRenderDeviceFactory device_factory);
```

Good:

```cpp
// Prefer class interfaces, delegate objects, or scoped testing helpers:
class CFX_DIBitmap {
 public:
  class ScopedFailNextCreateForTesting {
   public:
    FX_STACK_ALLOCATED();
    explicit ScopedFailNextCreateForTesting(FXDIB_Format expected_format);
    ~ScopedFailNextCreateForTesting();
    bool WasTriggered() const;
  };
};
```
