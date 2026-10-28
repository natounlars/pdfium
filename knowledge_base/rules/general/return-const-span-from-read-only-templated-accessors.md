---
name: pdfium/return-const-span-from-read-only-templated-accessors
description: When defining or calling read-only templated span accessors like GetScanlineAs<T>(), return pdfium::span<const T> and omit redundant const qualifiers in template arguments
rubric: readability
severity: nit
---

**Rule.** When defining read-only templated accessor methods that return a span
view over underlying data (such as CFX_DIBBase::GetScanlineAs<T>() const),
declare the return type as pdfium::span<const T> instead of pdfium::span<T>.
When calling such const-returning templated accessors, do not include const in
the template type argument; specify the unqualified element type T (such as
GetScanlineAs<FX_BGR_STRUCT<uint8_t>>()). Use mutable accessor methods such as
CFX_DIBitmap::GetWritableScanlineAs<T>() when write access is required.

**Why.** In C++, pdfium::span<T> provides a mutable view even when returned from
a const member function. Returning pdfium::span<const T> enforces
const-correctness and allows callers to supply T directly without redundant
const boilerplate. Omitting const at call sites keeps code clean and reinforces
the distinction between read-only accessors like GetScanlineAs<T>() and mutable
accessors like GetWritableScanlineAs<T>().

## Examples

Bad:

```cpp
// Definition returning mutable span from const method:
template <typename T>
pdfium::span<T> GetScanlineAs(int line) const {
  return fxcrt::reinterpret_span<T>(GetScanline(line));
}

// Call site with redundant 'const' in template argument:
auto src_span =
    src_bitmap->GetScanlineAs<const FX_BGR_STRUCT<uint8_t>>(row);
auto mask_span = bitmap->GetScanlineAs<const uint8_t>(row);
```

Good:

```cpp
// Definition returning const span:
template <typename T>
pdfium::span<const T> GetScanlineAs(int line) const {
  return fxcrt::reinterpret_span<const T>(GetScanline(line));
}

// Call site with unqualified type in template argument:
auto src_span =
    src_bitmap->GetScanlineAs<FX_BGR_STRUCT<uint8_t>>(row);
auto mask_span = bitmap->GetScanlineAs<uint8_t>(row);

// Mutable access uses GetWritableScanlineAs:
auto dst_span =
    dst_bitmap->GetWritableScanlineAs<FX_BGR_STRUCT<uint8_t>>(row);
```
