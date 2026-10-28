---
name: pdfium/prefer-as-bytes-over-reinterpret-cast-for-byte-spans
description: When converting containers, buffers, or spans to byte views, use pdfium::as_byte_span or pdfium::as_bytes instead of reinterpret_cast, reinterpret_span, or nested spans
rubric: readability
severity: nit
---

**Rule.** When creating read-only or writable byte spans (`pdfium::span<const
uint8_t>` or `pdfium::span<uint8_t>`) from containers, fixed-size buffers,
arrays, strings, or existing spans:
1. Use `pdfium::as_byte_span()` or `pdfium::as_writable_byte_span()` directly on containers, arrays, or objects. Do not wrap them in intermediate `pdfium::span()` or `pdfium::make_span()` calls before calling `pdfium::as_bytes()` or `pdfium::as_writable_bytes()`.
2. Use `pdfium::as_bytes()` or `pdfium::as_writable_bytes()` when the argument is already a `pdfium::span`.
3. Do not manually `reinterpret_cast` element pointers (e.g., to `const uint8_t*` or `char*`) with pointer-and-size span constructors, and avoid reinterpreting element types via `fxcrt::reinterpret_span<uint8_t>()` or `fxcrt::reinterpret_span<char>()`.

**Why.** `pdfium::as_byte_span()` and `pdfium::as_bytes()` (along with their
writable counterparts) deduce byte representations safely at compile time for
trivially copyable types while computing the correct byte extent. Using
dedicated byte-span helpers avoids unsafe pointer casting, eliminates verbose
`fxcrt::reinterpret_span` / `pdfium::make_span` boilerplate, and prevents
redundant nested span construction around containers.

## Examples

Bad:

```cpp
// 1. Manual reinterpret_cast and pointer-size construction
WideString wsName = WideString::FromUTF16LE(
    {reinterpret_cast<const uint8_t*>(variant.m_pVariantName.data()), len});

// 2. Verbose reinterpret_span on span-wrapped buffer
auto buf_span = fxcrt::reinterpret_span<uint8_t>(pdfium::make_span(buf));

// 3. Redundant intermediate span wrapper around container
WideString::FromUTF16LE(pdfium::as_bytes(pdfium::span(empty_buf)));
auto bytes = pdfium::as_writable_bytes(pdfium::make_span(buffer));
```

Good:

```cpp
// 1. Direct byte span conversion without pointer casts
WideString wsName =
    WideString::FromUTF16LE(pdfium::as_byte_span(variant.m_pVariantName));

// 2. Direct conversion from buffer/container
auto buf_span = pdfium::as_writable_byte_span(buf);

// 3. Direct conversion from container without intermediate span wrapping
WideString::FromUTF16LE(pdfium::as_byte_span(empty_buf));
auto bytes = pdfium::as_writable_byte_span(buffer);
```
