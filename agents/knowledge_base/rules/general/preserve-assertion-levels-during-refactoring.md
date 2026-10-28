---
name: pdfium/preserve-assertion-levels-during-refactoring
description: When refactoring, extracting helper functions, or moving existing logic, preserve original assertion levels (e.g., DCHECK) rather than inadvertently upgrading them to fatal CHECKs
rubric: change_scope
severity: nit
---

**Rule.** When refactoring, extracting helper functions, or moving existing
logic, preserve original assertion levels (such as DCHECK or DCHECK_*) instead
of inadvertently upgrading them to production-fatal CHECK assertions. If an
assertion upgrade is intentional, perform it in a dedicated change or clearly
document and validate the invariant.

**Why.** DCHECK assertions execute only in test and debug builds, whereas CHECK
assertions crash fatal in production release builds. Inadvertently upgrading
assertion levels during refactorings changes runtime behavior and risks
introducing unexpected production crashes on edge cases that previously ran
without crashing.

## Examples

Bad:

```cpp
// When extracting or moving existing code into a helper function:
case JpxDecodeAction::kUseRgb:
  // Inadvertently upgraded from DCHECK to CHECK during refactoring:
  CHECK_GE(jpx_info.channels, 3);
```

Good:

```cpp
// Preserving original assertion level during refactoring:
case JpxDecodeAction::kUseRgb:
  DCHECK_GE(jpx_info.channels, 3);
```
