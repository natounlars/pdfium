---
name: pdfium/strict-bound-to-avoid-empty-span-append
description: When validating padding or consumed offsets before slicing and appending remaining buffer data, use strict inequality (`<`) to prevent no-op empty span appends
rubric: readability
severity: should_fix
---

**Rule.** When validating padding, consumed byte counts, or offset values before
taking a remaining slice of a fixed-size buffer (e.g., `size - padding`) and
appending it to a destination, use strict inequality (`< size`) instead of `<=`
in the conditional check. This prevents constructing zero-length spans and
executing no-op append calls when no payload data remains.

**Why.** When `padding == size`, the computed slice length `size - padding`
evaluates to 0. Using strict inequality (`<`) avoids creating empty spans and
invoking redundant no-op append operations on boundary values.

## Examples

Bad:

```cpp
// If padding is 16, appending a 0-byte slice is a redundant no-op.
if (block_buf.back() <= 16) {
  dest_buf.AppendSpan(
      pdfium::span(block_buf).first(16 - block_buf.back()));
}
```

Good:

```cpp
// Strict comparison prevents constructing an empty span and calling AppendSpan().
if (block_buf.back() < 16) {
  dest_buf.AppendSpan(
      pdfium::span(block_buf).first(16 - block_buf.back()));
}
```
