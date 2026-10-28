---
name: pdfium/prefer-fixed-size-spans-in-fixed-width-helpers
description: When defining helper functions operating on fixed-size buffers or chunks, accept a fixed-size `pdfium::span<T, N>` instead of a dynamic span with an offset index
rubric: readability
severity: should_fix
---

**Rule.** When defining a helper function that operates on a fixed number of
elements or bytes, accept a fixed-size span (e.g. `pdfium::span<T, N>`) rather
than passing a dynamically sized span along with an offset index. Have callers
slice the input buffer using `.subspan<N>()` or `.first<N>()` before invoking
the helper.

**Why.** Accepting a fixed-size span encodes size expectations directly in the
function signature at compile time. This eliminates manual offset arithmetic,
redundant bounds checks, and runtime subspan slicing within the helper function.

## Examples

Bad:

```cpp
uint32_t ShaGetUint32(pdfium::span<const uint8_t> buffer, size_t index) {
  uint32_t val = 0;
  for (uint8_t byte : buffer.subspan(index, 4u)) {
    val = (val << 8) | byte;
  }
  return val;
}
```

Good:

```cpp
uint32_t ShaGetUint32(pdfium::span<const uint8_t, 4> buffer) {
  uint32_t val = 0;
  for (uint8_t byte : buffer) {
    val = (val << 8) | byte;
  }
  return val;
}
```
