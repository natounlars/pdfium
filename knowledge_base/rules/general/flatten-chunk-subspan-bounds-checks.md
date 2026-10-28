---
name: pdfium/flatten-chunk-subspan-bounds-checks
description: When reading fixed-size chunks at computed buffer offsets, check the start offset, slice remaining bytes into a subspan once, and branch on its size
rubric: readability
severity: nit
---

**Rule.** When reading fixed-size chunks (such as scanlines or records) from a
buffer at a computed offset, avoid deeply nested bounds checks against `(index +
1) * chunk_size` and `index * chunk_size`. Instead, verify the start offset,
extract a subspan of the remaining bytes once (e.g. `buffer.subspan(offset)`),
and branch on `remaining_bytes.size() >= chunk_size` to handle full chunks
versus partial chunks.

**Why.** Slicing the remaining buffer once avoids redundant offset and buffer
size arithmetic across multiple nested `if-else` branches, flattens control
flow, and cleanly separates full chunk processing from trailing partial chunk
handling.

## Examples

Bad:

```cpp
if (stream->GetSize() >= (line + 1) * pitch) {
  src_line = stream->GetSpan().subspan(line * pitch, pitch);
} else if (stream->GetSize() > line * pitch) {
  pdfium::span<const uint8_t> remaining =
      stream->GetSpan().subspan(line * pitch);
  // Handle partial scanline...
}
```

Good:

```cpp
if (stream->GetSize() > line * pitch) {
  pdfium::span<const uint8_t> remaining =
      stream->GetSpan().subspan(line * pitch);
  if (remaining.size() >= pitch) {
    src_line = remaining.first(pitch);
  } else {
    // Handle partial scanline...
  }
}
```
