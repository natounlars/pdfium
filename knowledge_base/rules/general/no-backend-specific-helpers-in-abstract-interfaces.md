---
name: pdfium/no-backend-specific-helpers-in-abstract-interfaces
description: When declaring methods on generic abstract base interfaces, do not add backend-specific virtual helpers; keep implementation-specific methods private to concrete derived classes.
rubric: design
severity: should_fix
---

**Rule.** Do not add backend- or implementation-specific virtual methods (such
as platform- or driver-specific helpers guarded by conditional compilation) to
generic abstract base interfaces. Keep implementation-specific helper methods
encapsulated as private members within the concrete derived classes that
implement the common interface.

**Why.** Exposing backend-specific helpers on shared abstract base classes
pollutes generic interfaces with implementation details and preprocessor guards
(`#if defined(...)`), breaking interface abstraction and forcing unrelated
backends to accommodate specialized methods.

## Examples

Bad:

```cpp
// In RenderDeviceDriverIface:
class RenderDeviceDriverIface {
 public:
  virtual ~RenderDeviceDriverIface() = default;
  virtual bool StartDIBits(RetainPtr<const CFX_DIBBase> bitmap, ...) = 0;

#if defined(_SKIA_SUPPORT_)
  virtual bool StartDIBitsSkia(RetainPtr<const CFX_DIBBase> bitmap, ...) = 0;
#endif
};
```

Good:

```cpp
// In CFX_SkiaDeviceDriver:
class CFX_SkiaDeviceDriver final : public RenderDeviceDriverIface {
 public:
  bool StartDIBits(RetainPtr<const CFX_DIBBase> bitmap, ...) override;

 private:
#if defined(_SKIA_SUPPORT_)
  bool StartDIBitsSkia(RetainPtr<const CFX_DIBBase> bitmap, ...);
#endif
};
```
