---
name: pdfium/document-automatic-lifecycle-vs-manual-sync
description: When documenting explicit synchronization, flush, or cache-invalidation methods, clearly distinguish between the normal automatic lifecycle and specific cases requiring manual synchronization
rubric: readability
severity: nit
---

**Rule.** When documenting manual synchronization, flush, or cache-invalidation
methods in header comments, clearly state the normal automatic lifecycle
behavior (such as automatic sync or flush on destruction) alongside the specific
scenarios that require explicit manual invocation. Do not write ambiguous
comments that imply callers must manually synchronize or flush before every read
or getter call.

**Why.** Vague or over-broad comments on manual sync methods mislead callers
into inserting redundant synchronization calls before every read operation,
adding unnecessary overhead and obscuring automatic lifecycle guarantees.

## Examples

Bad:

```cpp
// Note: `m_pBitmap` doesn't get the rendering result from the device driver's
// internal buffer until the driver is destroyed. If the rendering result is
// needed before driver destruction, this function must be called before
// reading through `GetBitmap()`.
bool SyncInternalBitmaps();
```

Good:

```cpp
// Syncs rendering progress from the internal device driver buffer to `m_pBitmap`.
//
// Note: Synchronization happens automatically when the device driver is
// destroyed. Call this method only when intermediate rendering results are
// needed without destroying the device driver.
bool SyncInternalBitmaps();
```
