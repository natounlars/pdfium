---
name: pdfium/store-static-buffers-in-structs-as-spans
description: When declaring structs or static lookup tables holding fixed string literals or byte buffers, use spans instead of raw pointers to preserve compile-time bounds
rubric: safety
severity: should_fix
---

**Rule.** In static lookup tables and constant structs holding fixed string
literals or byte buffers, use `pdfium::span` (such as `pdfium::span<const char>`
or `pdfium::span<const uint8_t>`) initialized with `pdfium::make_span()` or
array literals rather than raw pointers (`const char*`, `const uint8_t*`). Query
`.size()` on the span instead of computing runtime string or buffer lengths with
functions like `strlen()` or `WideString::WStringLength()`.

**Why.** Storing static strings and byte buffers as spans preserves array bounds
and sizes at compile time, eliminating runtime length calculation overhead and
avoiding unsafe pointer arithmetic or casts at call sites.

## Examples

Bad:

```cpp
struct Variant {
  const char* m_pFaceName;
  const char* m_pVariantName;
};
constexpr Variant kVariantNames[] = {
    {"DFKai-SB", "\x19\x6A\x77\x69\xD4\x9A\x00\x00"},
};
// ...
const auto* pName = reinterpret_cast<const unsigned short*>(variant.m_pVariantName);
size_t len = 2 * WideString::WStringLength(pName);
```

Good:

```cpp
struct Variant {
  const char* m_pFaceName;
  pdfium::span<const char> m_pVariantName;
};
constexpr Variant kVariantNames[] = {
    {"DFKai-SB", pdfium::make_span("\x19\x6A\x77\x69\xD4\x9A\x00\x00")},
};
// ...
size_t len = variant.m_pVariantName.size();
```
