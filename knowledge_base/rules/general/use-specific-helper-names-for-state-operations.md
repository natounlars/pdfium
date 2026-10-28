---
name: pdfium/use-specific-helper-names-for-state-operations
description: When defining helper functions that operate on specific internal state or relative buffers, use specific descriptive names rather than ambiguous generic names
rubric: readability
severity: nit
---

**Rule.** When defining helper methods or functions that operate on specific
internal state or relative data (such as previous or next scanlines, cached
buffers, or specific members), give them descriptive names reflecting that state
or source (e.g., `CopyPrevLine()` rather than `CopyLine()`). Reserve generic
names for functions that take arbitrary inputs or operate uniformly across
general state.

**Why.** Generic function names like `CopyLine()` or `ProcessBuffer()` are
ambiguous when the implementation has fixed source, destination, or relative
state semantics. Specific names make data flow and intent explicit at call sites
without requiring readers to inspect the helper implementation.

## Examples

Bad:

```cpp
// Generic name obscures that the helper specifically copies the preceding line.
void CJBig2_GRDProc::CopyLine(CJBig2_Image* image) {
  if (!line_prev1_.empty()) {
    image->CopyLine(line_,
                    line_prev1_.first(static_cast<size_t>(image->stride())));
  }
}
```

Good:

```cpp
// Descriptive name clearly communicates the source state at call sites.
void CJBig2_GRDProc::CopyPrevLine(CJBig2_Image* image) {
  if (!line_prev1_.empty()) {
    image->CopyLine(line_,
                    line_prev1_.first(static_cast<size_t>(image->stride())));
  }
}
```
