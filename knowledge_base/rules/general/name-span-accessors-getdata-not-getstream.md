---
name: pdfium/name-span-accessors-getdata-not-getstream
description: When naming accessor methods that return a contiguous buffer or span, use GetData or GetSpan rather than GetStream
rubric: readability
severity: nit
---

**Rule.** Name accessor methods that return a contiguous buffer or span
`GetData()`, `GetSpan()`, or `GetBuffer()` rather than `GetStream()`. Reserve
stream naming (`GetStream()`, `stream()`) for stream objects or streaming
reader/writer interfaces (such as `CPDF_Stream` or `IFX_SeekableReadStream`).

**Why.** A method returning a span or raw buffer provides direct random access
to contiguous memory rather than sequential streaming access. Using
`GetStream()` for memory buffers is misleading to callers and leaks internal
third-party abstractions (such as FreeType's `FT_Stream`).

## Examples

Bad:

```cpp
// Bad: Returns a direct contiguous memory buffer but named as a stream.
pdfium::span<const uint8_t> GetStream() const {
  return data_span_;
}
```

Good:

```cpp
// Good: Explicitly named for direct memory/span access.
pdfium::span<const uint8_t> GetData() const {
  return data_span_;
}

// Stream naming is reserved for stream reader/writer objects.
RetainPtr<const CPDF_Stream> GetStream() const {
  return stream_;
}
```
