---
name: pdfium/avoid-redundant-clamping-when-guard-ensures-bounds
description: When an enclosing conditional guard already guarantees that an expression remains within bounds, omit redundant std::min or std::clamp calls, defensive casts, and intermediate variables
rubric: readability
severity: nit
---

**Rule.** Do not add redundant std::min(), std::max(), or std::clamp() calls,
defensive static_casts, or temporary variables when an enclosing conditional
guard (such as size <= kMax / 2) already guarantees that the computed value or
new buffer size is within bounds. Pass the arithmetic expression directly to the
destination call (such as .resize(size * 2)).

**Why.** When an if guard or loop condition already enforces that an operation
cannot overflow or exceed a maximum bound, re-clamping with std::min or
std::clamp is dead logic that obscures control flow. Eliminating redundant
clamping, intermediate variables, and unnecessary casts simplifies call sites
and avoids clutter.

## Examples

Bad:

```cpp
if (result == DECODER_NEEDS_MORE_OUTPUT &&
    decoded_buffer.size() <= kMaxDecodeBytes / 2) {
  uint32_t new_decode_size =
      std::min(static_cast<uint32_t>(decoded_buffer.size()) * 2,
               static_cast<uint32_t>(kMaxDecodeBytes));
  decoded_buffer.resize(new_decode_size);
  continue;
}
```

Good:

```cpp
if (result == DECODER_NEEDS_MORE_OUTPUT &&
    decoded_buffer.size() <= kMaxDecodeBytes / 2) {
  decoded_buffer.resize(decoded_buffer.size() * 2);
  continue;
}
```
