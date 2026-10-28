---
name: pdfium/prefer-strongly-typed-getters-over-multiplexed-int-getters
description: Do not use multiplexed integer getters parameterized by enum IDs for heterogeneous attributes; prefer dedicated strongly typed getter methods.
rubric: design
severity: should_fix
---

**Rule.** Do not keep or introduce multiplexed getter functions (e.g. int
GetProperty(PropertyId) or int GetDeviceCaps(...)) that return weakly typed
integers when callers query heterogeneous attributes using fixed constants.
Prefer splitting them into dedicated, strongly typed getter methods with
appropriate return types (such as int, bool, or enum masks).

**Why.** Multiplexed integer getters force heterogeneous attributes (such as
dimensions, flags, and bitmasks) into a single weakly typed return type,
sacrificing compile-time type checking and requiring error-prone downstream
casts. Dedicated getters make caller code self-describing, eliminate
multiplexing switch statements, and enforce type safety.

## Examples

Bad:

```cpp
// Multiplexed query returning raw int for dimensions, bitmasks, and flags alike:
enum class DeviceCapsId { kWidth, kHeight, kRenderCaps };

class DeviceDriver {
 public:
  virtual int GetDeviceCaps(DeviceCapsId caps_id) const = 0;
};
```

Good:

```cpp
// Dedicated strongly typed getters for each capability / property:
class DeviceDriver {
 public:
  virtual int GetPixelWidth() const = 0;
  virtual int GetPixelHeight() const = 0;
  virtual Mask<RenderCapsFlag> GetRenderCaps() const = 0;
};
```
