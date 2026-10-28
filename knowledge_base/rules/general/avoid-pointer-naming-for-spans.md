---
name: pdfium/avoid-pointer-naming-for-spans
description: When converting raw pointer variables or parameters to span views (such as pdfium::span), update pointer-specific names (like _ptr suffixes) to _span or type-neutral identifiers
rubric: readability
severity: nit
---

**Rule.** When converting raw pointer variables, parameters, or members to span
views (`pdfium::span` or `base::span`), do not retain pointer-specific naming
such as `_ptr` suffixes or `p` prefixes. Rename the identifier to reflect that
it is a span (e.g., with a `_span` suffix) or use a clear, type-neutral name.

**Why.** Retaining pointer-specific naming after refactoring to a span is
misleading to readers because spans provide container and slice semantics rather
than raw pointer semantics.

## Examples

Bad:

```cpp
pdfium::span<uint8_t> byte_ptr = row_buf;
for (int i = 0; i < img_width; i++) {
  if (byte_ptr.front() == m_GifTransIndex) {
    byte_ptr.front() = m_GifBgIndex;
  }
  byte_ptr = byte_ptr.subspan(1);
}
```

Good:

```cpp
pdfium::span<uint8_t> byte_span = row_buf;
for (int i = 0; i < img_width; i++) {
  if (byte_span.front() == m_GifTransIndex) {
    byte_span.front() = m_GifBgIndex;
  }
  byte_span = byte_span.subspan(1);
}
```
