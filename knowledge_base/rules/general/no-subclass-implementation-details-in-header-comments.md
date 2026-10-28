---
name: pdfium/no-subclass-implementation-details-in-header-comments
description: When documenting methods in wrapper or interface headers, describe the public contract and do not leak concrete subclass or driver implementation details
rubric: readability
severity: nit
---

**Rule.** Do not describe concrete subclass, backend, or driver implementation
details (such as specific derived class names, internal member fields, or
driver-specific sync mechanisms) in wrapper or interface header comments. Keep
public header documentation focused on the public contract and behavioral
semantics without leaking internal details of concrete implementations.

**Why.** Wrapper and interface classes exist to abstract away underlying drivers
and concrete implementations. Documenting subclass- or driver-specific details
in header comments breaks encapsulation, tightly couples the interface
documentation to specific backends, and confuses callers about the general API
contract.

## Examples

Bad:

```cpp
// For the case when `m_pDeviceDriver` is `CFX_SkiaDeviceDriver` only:
// Syncs rendering progress from `m_pDeviceDriver->m_pBitmap` to `m_pBitmap`.
// Note: Syncing happens automatically on destruction; this forces early sync.
void SyncInternalBitmaps();
```

Good:

```cpp
// Synchronizes any buffered rendering state between internal bitmaps.
void SyncInternalBitmaps();
```
