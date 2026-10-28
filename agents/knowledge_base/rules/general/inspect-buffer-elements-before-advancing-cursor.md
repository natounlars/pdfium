---
name: pdfium/inspect-buffer-elements-before-advancing-cursor
description: When parsing or scanning buffers and streams, inspect elements at the current position before advancing rather than speculatively incrementing and stepping back on delimiters or mismatches
rubric: readability
severity: should_fix
---

**Rule.** When scanning, parsing, or iterating over a buffer, string, or stream
with an index or cursor variable, inspect the element at the current position
first and advance only upon matching or consuming valid input. Do not
post-increment the index or cursor during element access and subsequently
decrement it (step back) upon hitting delimiters, mismatches, or exit
conditions.

**Why.** Speculatively post-incrementing a cursor when reading an element and
stepping back on mismatch or delimiter creates multiple index mutations per
iteration, obscures slice and length calculations, and increases the likelihood
of off-by-one or underflow errors. Inspecting elements in place keeps cursor
movement monotonic, clear, and bounds-safe.

## Examples

Bad:

```cpp
// Variant 1: Post-incrementing in a loop and stepping back on delimiter.
while (cur_position_ < data_.size()) {
  uint8_t cur_char = data_[cur_position_++];
  if (PDFCharIsDelimiter(cur_char) || PDFCharIsWhitespace(cur_char)) {
    cur_position_--;
    break;
  }
}

// Variant 2: Speculatively advancing and decrementing on mismatch.
cur_char = data_[cur_position_++];
if (cur_char != '>') {
  --cur_position_;
}
```

Good:

```cpp
// Variant 1: Inspect in place and advance only on continuation.
while (cur_position_ < data_.size()) {
  uint8_t cur_char = data_[cur_position_];
  if (PDFCharIsDelimiter(cur_char) || PDFCharIsWhitespace(cur_char)) {
    break;
  }
  ++cur_position_;
}

// Variant 2: Inspect in place and advance only upon matching.
if (data_[cur_position_] == '>') {
  ++cur_position_;
}
```
