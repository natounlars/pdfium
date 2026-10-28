---
name: pdfium/avoid-informal-or-pejorative-comments
description: When writing code comments, avoid informal, subjective, or pejorative remarks and instead document concrete technical invariants and hazards or omit uninformative comments
rubric: readability
severity: nit
---

**Rule.** Avoid adding informal, subjective, or pejorative remarks in code
comments (such as labeling callers or APIs as 'evil', 'ugly', or 'hacky').
Instead, document the concrete technical contract, invariants, or safety
hazards, or omit the comment entirely if it adds no meaningful technical value.

**Why.** Informal or emotional commentary clutters the codebase without
conveying the actual technical invariants, ownership rules, or safety hazards
needed by callers and future maintainers.

## Examples

Bad:

```cpp
// All callers of this are evil.
pdfium::span<uint8_t> GetMutableSpan();
```

Good:

```cpp
// Returns a mutable span over the internal buffer. Callers must ensure
// concurrent access is synchronized.
pdfium::span<uint8_t> GetMutableSpan();
```
