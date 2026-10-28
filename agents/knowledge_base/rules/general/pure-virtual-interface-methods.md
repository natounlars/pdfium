---
name: pdfium/pure-virtual-interface-methods
description: When declaring virtual methods in interface classes, make required contract methods pure virtual (= 0), but provide base default implementations for common trivial behaviors.
rubric: design
severity: should_fix
---

**Rule.** In interface classes (such as `*Iface`), declare required subclass
methods without a universal default as pure virtual (`virtual ... = 0;`) to
enforce implementation by derived classes. Conversely, when multiple subclasses
share a common or trivial default behavior (such as returning 0, false, or a
no-op), provide a default implementation in the interface's `.cpp` file rather
than making the method pure virtual and forcing every subclass to write
identical boilerplate stubs.

**Why.** Declaring mandatory contract methods as pure virtual ensures the
compiler catches omitted overrides in derived classes. However, forcing pure
virtual on methods with standard default behaviors forces every subclass to
duplicate trivial stubs; providing a base default implementation keeps derived
classes concise by allowing them to override only when non-default behavior is
needed.

## Examples

Bad:

```cpp
// Bad: Pure virtual for common default returns forces duplicate stubs:
class RenderDeviceDriverIface {
 public:
  virtual int GetHorzSize() const = 0;
  virtual int GetVertSize() const = 0;
};
int CFX_AggDeviceDriver::GetHorzSize() const { return 0; }
int CFX_AggDeviceDriver::GetVertSize() const { return 0; }
int CFX_SkiaDeviceDriver::GetHorzSize() const { return 0; }

// Bad: Dummy default implementation for a required driver capability:
class DeviceIface {
 public:
  virtual void FlushRequiredOutput();
};
void DeviceIface::FlushRequiredOutput() {}  // Subclasses might omit required logic!
```

Good:

```cpp
// Good: Provide default implementation in .cpp for common default behaviors:
class RenderDeviceDriverIface {
 public:
  virtual int GetHorzSize() const;
  virtual int GetVertSize() const;
};
int RenderDeviceDriverIface::GetHorzSize() const { return 0; }
int RenderDeviceDriverIface::GetVertSize() const { return 0; }
// Subclasses only override if they provide non-default dimensions.

// Good: Declare mandatory contract methods as pure virtual:
class DeviceIface {
 public:
  virtual void FlushRequiredOutput() = 0;
};
```
