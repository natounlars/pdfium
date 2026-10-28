---
name: pdfium/avoid-unconditional-temporary-buffer-allocation
description: When preparing temporary transformation or conversion buffers, avoid unconditionally allocating heap containers if bypass paths or matching formats can use source data directly
rubric: safety
severity: should_fix
---

**Rule.** Avoid unconditionally allocating or sizing temporary conversion,
transformation, or intermediate row buffers (such as std::vector or DataVector)
when certain codepaths, bypass paths, or matching input/output formats can
operate directly on the source buffer. Declare the buffer without sizing or
defer its allocation, and only allocate or .resize() the buffer when conversion
is actually required.

**Why.** Unconditionally allocating intermediate buffers incurs unnecessary heap
allocation and memory zeroing on fast paths where source data can be forwarded
directly without transformation.

## Examples

Bad:

```cpp
// Bad: Allocates and zeroes row_buffer unconditionally even when
// components == 4 requires no conversion.
std::vector<uint8_t> row_buffer(dst_row_bytes);
if (components_ == 4) {
  ConsumeRow(src_span);
} else {
  ConvertRow(src_span, row_buffer);
  ConsumeRow(row_buffer);
}
```

Good:

```cpp
// Good: Defers allocation until conversion is actually needed.
std::vector<uint8_t> row_buffer;
if (components_ == 4) {
  ConsumeRow(src_span);
} else {
  row_buffer.resize(dst_row_bytes);
  ConvertRow(src_span, row_buffer);
  ConsumeRow(row_buffer);
}
```
