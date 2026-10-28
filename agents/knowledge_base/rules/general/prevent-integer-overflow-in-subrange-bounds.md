---
name: pdfium/prevent-integer-overflow-in-subrange-bounds
description: When calculating subranges, slices, or range endpoints (start + length), guard against overflow with safe math or capacity subtraction, and verify non-negative offsets and buffer bounds
rubric: readability
severity: should_fix
---

**Rule.** When calculating subranges, slices, or range endpoints (such as `start
+ length` or `offset + count`) for bounds validation or passing to downstream
APIs, guard against integer overflow and verify that endpoints remain within
buffer bounds. Check remaining capacity via subtraction (e.g. `count > length -
offset`), compute endpoints with safe math utilities (such as
`pdfium::CheckAdd`, `FX_SAFE_INT32`, or `pdfium::CheckedNumeric`), validate both
`.IsValid()` and `endpoint <= buffer_size` before passing values (or document
caller preconditions guaranteeing bounds), or delegate slicing to safe string
view / span helpers (`.subspan()`, `.Substr()`). Additionally, when using signed
integers with safe math, explicitly verify that starting offsets are
non-negative (e.g. `start < 0`), as safe math prevents overflow but does not
reject negative start indices.

**Why.** Unchecked addition of integer offsets and lengths can overflow or
exceed buffer limits, allowing out-of-bounds requests to bypass bounds checks or
passing invalid wrapped indices to downstream library APIs, resulting in memory
corruption or undefined behavior. Furthermore, safe arithmetic helpers only
check for numeric overflow and underflow; passing a negative starting offset
with a positive length produces a valid non-overflow result that can allow
invalid negative indices to slip past validation.

## Examples

Bad:

```cpp
// Bad: offset + count can overflow and bypass bounds checks.
if (!IsValidIndex(first) || !IsValidIndex(first + count - 1)) {
  return ByteString();
}

// Bad: line_start + line_length can overflow before calling library API.
ubidi_setLine(paragraph_bidi.get(), line_start, line_start + line_length,
              line_bidi.get(), &status);

// Bad: safe math checks overflow but allows negative start offsets (e.g. start = -2, length = 5).
if (line_length <= 0) {
  return runs;
}
FX_SAFE_INT32 safe_line_end = pdfium::CheckAdd(line_start, line_length);
if (!safe_line_end.IsValid()) {
  return runs;
}
```

Good:

```cpp
// Good: use subtraction or safe string view slicing to validate bounds.
if (!IsValidIndex(first) || count > GetLength() - first) {
  return ByteString();
}

// Good: verify non-negative start offset, check overflow with safe math, and validate buffer bounds.
if (line_start < 0 || line_length <= 0) {
  return runs;
}
FX_SAFE_INT32 safe_line_end = pdfium::CheckAdd(line_start, line_length);
if (!safe_line_end.IsValid() || safe_line_end.ValueOrDie() > utf16_text_.size()) {
  return runs;
}
ubidi_setLine(paragraph_bidi.get(), line_start, safe_line_end.ValueOrDie(),
              line_bidi.get(), &status);
```
