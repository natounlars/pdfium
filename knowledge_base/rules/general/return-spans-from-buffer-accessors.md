---
name: pdfium/return-spans-from-buffer-accessors
description: When exposing contiguous buffers or collections from accessors, return pdfium::span rather than raw pointers, container references, or nullable container pointers, returning empty spans when absent
rubric: safety
severity: should_fix
---

**Rule.** When designing or implementing accessor methods for contiguous
buffers, scanlines, arrays, or sequence containers (such as std::vector,
DataVector, FixedSizeDataVector), return pdfium::span<T> or pdfium::span<const
T> rather than raw pointers (such as T*, const T*, uint8_t*), const container
references (such as const std::vector<T>&, const DataVector<T>&), or nullable
container pointers (such as const std::vector<T>*). Avoid returning bare
pointers that discard extent and bounds information or exposing internal
container storage implementations. Additionally, ensure span() and buffer
accessors can be called unconditionally on unpopulated, empty, or absent objects
by safely returning a valid empty span ({}) rather than requiring callers to
check has_data() or test pointers for null beforehand.

**Why.** Returning raw pointers from buffer accessors discards size and bounds
information, forcing callers to make external size assumptions wrapped in
UNSAFE_BUFFERS and increasing out-of-bounds risks. Returning const container
references couples callers to specific container storage types, preventing
internal storage refactoring. Returning nullable container pointers introduces
unnecessary null-checking boilerplate at call sites. Returning pdfium::span
provides a lightweight, non-owning, bounds-safe view. Furthermore, returning
valid empty spans ({}) when the backing container or object is null or absent
allows unconditional range-based loops and safe access without error-prone
has_data() or null checks.

## Examples

Bad:

```cpp
// Bad: returning raw pointers forces callers into unsafe bounds assumptions.
virtual uint8_t* PngAskScanlineBuf(int line) = 0;
const uint8_t* GetArray() const { return array_.data(); }

// Bad: returning const container references exposes internal storage types.
const DataVector<uint8_t>& GetRow() const { return row_; }
const std::vector<float>& GetCoords() const { return coords_; }

// Bad: returning nullable container pointer requires null checks at call sites.
const std::vector<ByteString>* GetGraphicsResourceNames() const;

// Bad: requiring callers to check has_data() before calling span().
pdfium::span<const uint8_t> span() const {
  return UNSAFE_BUFFERS(pdfium::span(data(), Fx2DSizeOrDie(stride_, height_)));
}
```

Good:

```cpp
// Good: accessors return pdfium::span directly.
virtual pdfium::span<uint8_t> PngAskScanlineBuf(int line) = 0;
pdfium::span<const uint8_t> GetArray() const { return array_; }

// Good: returns non-owning span views without exposing container types.
pdfium::span<const uint8_t> GetRow() const { return row_; }
pdfium::span<const float> GetCoords() const { return coords_; }

// Good: returns empty span on absent data, enabling direct iteration without null checks.
pdfium::span<const ByteString> GetGraphicsResourceNames() const;

// Good: unconditionally safe because dimensions are zero when data() is null.
pdfium::span<const uint8_t> span() const {
  return UNSAFE_BUFFERS(pdfium::span(data(), Fx2DSizeOrDie(stride_, height_)));
}
```
