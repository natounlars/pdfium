---
name: pdfium/core/omit-param-hints-in-decoder-buffer-growth-retries
description: When recursively retrying stream decoding or decompression with a grown buffer, pass nullptr for parameter dictionaries to avoid re-evaluating initial size hints
rubric: correctness
severity: blocking
---

**Rule.** When recursively retrying stream decoding or decompression with an
expanded buffer size upon needing more output, do not forward parameter
dictionaries containing initial size hints (such as `Length1`). Pass `nullptr`
for the parameter dictionary in recursive retries so the dynamically calculated
buffer size is preserved rather than overridden.

**Why.** Stream parameter dictionaries provide estimation hints intended solely
for the initial allocation attempt. Re-applying them during recursive buffer
growth can re-evaluate or cap the buffer to the original undersized hint,
preventing progress and causing infinite recursion or truncated output.

## Examples

Bad:

```cpp
if (estimated_decode_size != kMaxDecodeSize) {
  uint32_t new_decode_size = std::min(
      estimated_decode_size * 2, static_cast<uint32_t>(kMaxDecodeSize));
  return Decode(src_span, params, new_decode_size);
}
```

Good:

```cpp
if (estimated_decode_size != kMaxDecodeSize) {
  uint32_t new_decode_size = std::min(
      estimated_decode_size * 2, static_cast<uint32_t>(kMaxDecodeSize));
  // Pass nullptr for params so the recursive attempt uses the grown buffer size
  // rather than re-evaluating initial hints like Length1.
  return Decode(src_span, nullptr, new_decode_size);
}
```
