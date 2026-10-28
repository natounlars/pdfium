---
name: pdfium/keep-forwarding-wrapper-and-interface-method-names-consisten
description: When defining forwarding wrapper methods and abstract interface methods, keep their names consistent and avoid implementation-specific naming on abstract interfaces
rubric: readability
severity: should_fix
---

**Rule.** Keep method names consistent between wrapper or facade classes and the
underlying interface methods they directly delegate to. Additionally, name
abstract interface methods according to generic operations rather than
implementation-specific mechanics of a single subclass.

**Why.** Mismatched names between forwarding methods and delegated interface
methods increase cognitive overhead and obscure call chains. Abstract interfaces
should remain generic so they do not leak the internal terminology or mechanics
of specific backend implementations.

## Examples

Bad:

```cpp
// Abstract interface leaks subclass-specific mechanics:
class DriverIface {
 public:
  virtual ~DriverIface() = default;
  virtual bool SyncRenderingResultToOriginalBitmap() = 0;
};

// Wrapper delegates under a mismatched, generic name:
bool RenderDevice::SyncInternalBitmaps() {
  return driver_->SyncRenderingResultToOriginalBitmap();
}
```

Good:

```cpp
// Abstract interface uses a generic, implementation-agnostic name:
class DriverIface {
 public:
  virtual ~DriverIface() = default;
  virtual bool SyncInternalBitmaps() = 0;
};

// Wrapper delegates under a consistent name:
bool RenderDevice::SyncInternalBitmaps() {
  return driver_->SyncInternalBitmaps();
}
```
