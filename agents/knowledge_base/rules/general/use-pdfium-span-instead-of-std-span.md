---
name: pdfium/use-pdfium-span-instead-of-std-span
description: When creating, passing, or storing contiguous buffer views, use pdfium::span instead of banned std::span or absl::Span, wrapping raw pointer-and-size constructors with UNSAFE_BUFFERS.
rubric: readability
severity: should_fix
---

**Rule.** Do not use `std::span`, `#include <span>`, or `absl::Span` in PDFium
code; use `pdfium::span` (from `core/fxcrt/span.h`) instead. When constructing a
`pdfium::span` or `pdfium::make_span` from a raw pointer and size or count, wrap
the constructor call in `UNSAFE_BUFFERS(...)`.

**Why.** `std::span` is banned across the project in favor of `pdfium::span`,
which integrates with PDFium containers, bounds checks, and helper utilities.
Constructing spans from raw pointer-and-size pairs performs uninstrumented
buffer indexing that requires explicit `UNSAFE_BUFFERS(...)` annotation to audit
memory safety.

## Examples

Bad:

```cpp
#include <span>

auto src_bgra =
    std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(src_ptr),
                             skia_output_buffer_->rowBytes());
auto dst_bgr = std::span<uint8_t>(dst_ptr, width * 3);
```

Good:

```cpp
#include "core/fxcrt/span.h"

// SAFETY: `src_ptr` points to at least `rowBytes()` initialized bytes.
auto src_bgra = UNSAFE_BUFFERS(
    pdfium::span(reinterpret_cast<const uint8_t*>(src_ptr),
                 skia_output_buffer_->rowBytes()));
// SAFETY: `dst_ptr` allocated with capacity `width * 3`.
auto dst_bgr = UNSAFE_BUFFERS(pdfium::span(dst_ptr, width * 3));
```
