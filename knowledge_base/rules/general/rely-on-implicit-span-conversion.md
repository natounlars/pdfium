---
name: pdfium/rely-on-implicit-span-conversion
description: When passing, returning, constructing, or reinterpreting spans, rely on implicit conversion and template argument deduction rather than explicit template arguments, make_span(), or redundant .span()
rubric: readability
severity: should_fix
---

**Rule.** When passing, returning, constructing, or converting `pdfium::span`
(or `fxcrt::span` / `base::span`) instances from contiguous containers, arrays,
or pointer buffers:

1. **Rely on implicit conversion**: When passing or returning contiguous containers (such as `FixedSizeDataVector`, `std::vector`, or `std::array`) or fixed-size C-style arrays (`T arr[N]`) to functions expecting a span, pass or return the container/array directly. Do not explicitly construct spans using `.span()`, `{arr, size}`, `pdfium::make_span(...)`, or `pdfium::span(arr, size)`.
2. **Direct slicing on containers**: For containers that provide direct slicing member methods (such as `FixedSizeDataVector`), call `.subspan()`, `.first()`, or `.last()` directly on the container without chaining through `.span()`.
3. **CTAD for explicit span construction**: When explicitly constructing a span (such as from a pointer and size pair, or when wrapping a container like `std::array` to invoke `.subspan()`), rely on Class Template Argument Deduction (CTAD) (e.g., `pdfium::span(ptr, size)` or `pdfium::span(buf).first(...)`) instead of explicitly specifying template arguments like `pdfium::span<T>(...)`.
4. **Deduce source element type with `fxcrt::reinterpret_span`**: When converting span element types with `fxcrt::reinterpret_span`, pass a `pdfium::span` (using `pdfium::span(container)` or `.span()`) so the source element type is deduced automatically. Provide only the destination type template argument (`fxcrt::reinterpret_span<DestType>(...)`) rather than explicitly specifying both source and destination types (`fxcrt::reinterpret_span<DestType, SourceType>(...)`).

**Why.** Contiguous containers and fixed-size arrays implicitly convert to
`pdfium::span`, with span extent and element types automatically deduced at
compile time. Writing `.span()`, `make_span()`, `{arr, size}`, or explicit
template parameters (`span<T>`) introduces unnecessary syntactic boilerplate and
visual noise without adding type safety. Similarly, specifying both source and
destination types in `fxcrt::reinterpret_span<DestType, SourceType>` adds
redundant boilerplate when passing a span enables template argument deduction to
infer the source element type. Relying on implicit conversions and template
deduction makes call sites concise, prevents size/type divergence, and
simplifies refactoring.

## Examples

Bad:

```cpp
// Explicit brace initialization or .span() when implicit conversion works:
FX_ARGB pal[CFX_DIBBase::kPaletteSize];
BuildPaletteFrom1BppSource(m_pSource, {pal, CFX_DIBBase::kPaletteSize});
ConsumeSpan(buffer.span());

// Redundant .span() chaining before slicing FixedSizeDataVector:
pdfium::span<uint8_t> dest = m_InterBuf.span().subspan(row * pitch, pitch);

// Explicit template arguments instead of CTAD:
return pdfium::span<uint8_t>(line_buf_).first(src_pitch_value);
result->mapping_ = UNSAFE_BUFFERS(pdfium::span<const uint8_t>(
    static_cast<const uint8_t*>(ptr), static_cast<size_t>(sb.st_size)));

// Explicitly specifying both source and destination types in reinterpret_span:
auto data = fxcrt::reinterpret_span<uint32_t, uint8_t>(scanline_buf);
auto pixels = fxcrt::reinterpret_span<uint32_t, uint8_t>(pdfium::span(data_vec));
```

Good:

```cpp
// Rely on implicit conversion for arrays and containers:
FX_ARGB pal[CFX_DIBBase::kPaletteSize];
BuildPaletteFrom1BppSource(m_pSource, pal);
ConsumeSpan(buffer);

// Call slicing methods directly on FixedSizeDataVector:
pdfium::span<uint8_t> dest = m_InterBuf.subspan(row * pitch, pitch);

// Rely on CTAD to deduce element types automatically:
return pdfium::span(line_buf_).first(src_pitch_value);
result->mapping_ = UNSAFE_BUFFERS(pdfium::span(
    static_cast<const uint8_t*>(ptr), static_cast<size_t>(sb.st_size)));

// Pass a span and specify only the destination type in reinterpret_span:
auto byte_span = pdfium::span(scanline_buf);
auto data = fxcrt::reinterpret_span<uint32_t>(byte_span);
auto pixels = fxcrt::reinterpret_span<uint32_t>(pdfium::span(data_vec));
```
