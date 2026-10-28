---
name: pdfium/inject-failure-hooks-at-shared-components
description: When designing failure injection for error handling tests, provide scoped failure hooks at shared underlying components instead of ad-hoc test-only parameters in high-level APIs
rubric: design
severity: should_fix
---

**Rule.** When testing error handling, resource exhaustion, or allocation
failures, provide reusable scoped failure hooks (such as RAII
ScopedFailNext*ForTesting helpers) at the underlying shared resource or
component level. Do not expose ad-hoc test-only entry points, factory
parameters, or bypass flags in high-level public or subsystem caller APIs.

**Why.** Placing failure injection hooks at underlying shared components allows
deterministic testing of hard-to-reach error paths across multiple call sites
and subsystems without polluting high-level APIs with test-only parameters or
maintenance overhead.

## Examples

Bad:

```cpp
// Bad: High-level API exposed ad-hoc test-only factory to inject failure
int FPDF_StartProgressiveRenderWithDeviceFactory(
    FPDF_BITMAP bitmap,
    FPDF_PAGE page,
    ...,
    ProgressiveRenderDeviceFactory device_factory);
```

Good:

```cpp
// Good: Reusable scoped failure hook at the underlying shared component
class CFX_DIBitmap final : public CFX_DIBBase {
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
