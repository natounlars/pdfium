---
name: pdfium/bound-stream-span-accessors-with-size
description: When exposing stream or buffer accessors at the current read offset, accept an explicit size parameter and return a bounded subspan rather than an unbounded remainder
rubric: safety
severity: should_fix
---

**Rule.** When implementing stream, parser, or buffer reader methods that expose
a span at the current read offset or cursor, require an explicit size or element
count parameter and return a bounded subspan (`span.subspan(offset, size)`). Do
not return an unconstrained span of all remaining bytes
(`span.subspan(offset)`).

**Why.** Returning an unbounded span of all remaining stream bytes delegates
chunk bounds enforcement to callers and risks overreading into adjacent rows,
segments, or records. Requiring an explicit size parameter bounds the view to
the intended chunk length and triggers internal bounds validation in
`subspan()`.

## Examples

Bad:

```cpp
// Returns unconstrained span of all remaining bytes from the current offset.
pdfium::span<const uint8_t> BitStream::GetCurrentSpan() const {
  return span_.subspan(byte_offset_);
}

// Call site can easily overread into subsequent data rows.
fxcrt::spancpy(dest_row, stream->GetCurrentSpan());
```

Good:

```cpp
// Accepts explicit size and validates/bounds the subspan to the requested chunk.
pdfium::span<const uint8_t> BitStream::GetCurrentSpan(size_t size) const {
  return span_.subspan(byte_offset_, size);
}

// Call site is strictly bounded to the requested row stride.
fxcrt::spancpy(dest_row, stream->GetCurrentSpan(stride));
```
