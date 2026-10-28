---
name: pdfium/return-remaining-subspan-from-span-helpers
description: When implementing helper functions that sequentially write into or consume elements from a span, return the remaining subspan rather than written counts or offsets
rubric: readability
severity: should_fix
---

**Rule.** When defining helper functions that sequentially write into, parse, or
consume elements from a `pdfium::span` (or `base::span`), return the remaining
unused subspan instead of returning the number of elements written or consumed.
Callers should reassign the returned subspan directly rather than manually
tracking offset variables and calling `.subspan()`.

**Why.** Returning the remaining subspan simplifies sequential writing and
parsing pipelines by allowing callers to advance their buffer span directly
across successive calls. This eliminates redundant local offset or count
variables and avoids repetitive, error-prone manual `.subspan()` calculations at
every call site.

## Examples

Bad:

```cpp
// Helper returns count written; caller must manually slice subspan.
size_t AppendPattern(pdfium::span<uint8_t> target,
                     pdfium::span<const uint8_t> pattern);

size_t written = AppendPattern(result_span, pattern);
result_span = result_span.subspan(written);
```

Good:

```cpp
// Helper returns remaining subspan; caller advances span directly.
pdfium::span<uint8_t> AppendPattern(pdfium::span<uint8_t> target,
                                    pdfium::span<const uint8_t> pattern);

result_span = AppendPattern(result_span, pattern);
```
