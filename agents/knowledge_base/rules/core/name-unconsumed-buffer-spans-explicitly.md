---
name: pdfium/core/name-unconsumed-buffer-spans-explicitly
description: When returning remaining buffer data from classes with an internal read cursor, name accessors GetUnconsumedSpan() rather than GetSpan()
rubric: readability
severity: should_fix
---

**Rule.** When a buffer or stream class tracks an internal read position or
cursor, explicitly name methods returning the remaining unread slice (e.g.
`GetUnconsumedSpan()` or `GetRemainingSpan()`). Reserve `GetSpan()` or
`GetBufferSpan()` for methods that return a span across the entire underlying
buffer.

**Why.** In buffer and stream abstractions, callers conventionally expect
`GetSpan()` to encompass the full underlying buffer. Returning only the
unconsumed portion under `GetSpan()` creates semantic ambiguity and risks
callers assuming the span covers the entire buffer.

## Examples

Bad:

```cpp
class CFX_CodecMemory {
 public:
  // Returns a span over the unconsumed contents of the buffer.
  pdfium::span<uint8_t> GetSpan() {
    return {buffer_.get() + pos_, size_ - pos_};
  }
};
```

Good:

```cpp
class CFX_CodecMemory {
 public:
  // Returns a span over the unconsumed contents of the buffer.
  pdfium::span<uint8_t> GetUnconsumedSpan() {
    return GetBufferSpan().subspan(pos_);
  }

  // Returns a span over the full underlying buffer.
  pdfium::span<uint8_t> GetBufferSpan() {
    return UNSAFE_BUFFERS(pdfium::span(buffer_.get(), size_));
  }
};
```
