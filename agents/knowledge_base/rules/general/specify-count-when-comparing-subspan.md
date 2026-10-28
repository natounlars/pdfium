---
name: pdfium/specify-count-when-comparing-subspan
description: When comparing a buffer slice against a fixed-size span or pattern using operator==, pass count to subspan(offset, count) rather than single-argument subspan(offset)
rubric: correctness
severity: should_fix
---

**Rule.** When comparing a slice of a buffer or span against a fixed-size span
or pattern using operator== (or !=), pass the element count using
subspan(offset, count) or .first(count) rather than calling single-argument
subspan(offset). Single-argument subspan(offset) creates a view extending to the
end of the buffer, which fails equality comparisons unless the remaining buffer
length matches the pattern length exactly.

**Why.** pdfium::span::operator== checks both length equality and element-wise
equivalence. Calling subspan(offset) without a count parameter defaults to the
remainder of the buffer, causing equality checks against fixed-size pattern
blocks to evaluate to false whenever the buffer has more trailing data than the
pattern length.

## Examples

Bad:

```cpp
// subspan(offset) extends to end of buffer; operator== fails because lengths differ.
while (byte_pos < max_byte - kBulkReadSize &&
       data_buf.subspan(static_cast<size_t>(byte_pos)) == skip_block) {
  byte_pos += kBulkReadSize;
}
```

Good:

```cpp
// Pass count so the subspan matches skip_block's length.
while (byte_pos < max_byte - kBulkReadSize &&
       data_buf.subspan(static_cast<size_t>(byte_pos),
                        static_cast<size_t>(kBulkReadSize)) == skip_block) {
  byte_pos += kBulkReadSize;
}
```
