---
name: pdfium/prefer-span-first-over-subspan-zero
description: When slicing a span, prefer .first(count) for prefixes, .last(count) for suffixes, and two-argument .subspan(offset, count) over chained slicing
rubric: readability
severity: nit
---

**Rule.** When slicing a `pdfium::span` or `base::span`, use direct, idiomatic
slicing helpers:
- Prefer `span.first(count)` (or `span.first<N>()`) over `span.subspan(0, count)` (or `span.subspan<0, N>()`) when extracting a leading prefix.
- Prefer `span.last(count)` (or `span.last<N>()`) over calculating trailing offsets with `span.subspan(span.size() - count, count)`.
- Use the two-argument `span.subspan(offset, count)` instead of chaining `.subspan(offset).first(count)` when slicing by offset and length.

**Why.** Direct slicing methods (`.first()` and `.last()`) explicitly
communicate slicing intent, eliminate redundant zero-offset arguments, and avoid
error-prone offset arithmetic (e.g. `size() - count`). Similarly, using
two-argument `.subspan(offset, count)` is cleaner and avoids creating redundant
intermediate span objects compared to chaining `.subspan().first()`.

## Examples

Bad:

```cpp
// Leading prefix: redundant offset 0
pdfium::span<const uint32_t> prefix = palette.subspan(0, palette_size);
auto font_span = pdfium::make_span(kFontSizeSteps).subspan(0, span_size);

// Trailing suffix: redundant size arithmetic
pdfium::span<const uint8_t> suffix =
    buffer.subspan(buffer.size() - tail_size, tail_size);

// Offset and count: chained calls
pdfium::span<const uint8_t> slice =
    source->GetScanline(row).subspan(src_offset).first(bytes_to_copy);
```

Good:

```cpp
// Leading prefix: use .first()
pdfium::span<const uint32_t> prefix = palette.first(palette_size);
auto font_span = pdfium::make_span(kFontSizeSteps).first(span_size);

// Trailing suffix: use .last()
pdfium::span<const uint8_t> suffix = buffer.last(tail_size);

// Offset and count: use two-argument .subspan(offset, count)
pdfium::span<const uint8_t> slice =
    source->GetScanline(row).subspan(src_offset, bytes_to_copy);
```
