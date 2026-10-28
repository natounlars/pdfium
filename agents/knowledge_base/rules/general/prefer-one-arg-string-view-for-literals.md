---
name: pdfium/prefer-one-arg-string-view-for-literals
description: When constructing ByteStringView, WideStringView, or std::string_view from a string literal, use the 1-argument constructor with the exact literal rather than pointer-and-size construction
rubric: safety
severity: should_fix
---

**Rule.** When constructing a `ByteStringView`, `WideStringView`, or
`std::string_view` from a compile-time string literal, pass the exact string
literal directly to the safe 1-argument constructor (or implicit conversion).
Avoid passing an explicit length to the 2-argument pointer-and-length
constructor or wrapping string literal slicing in `UNSAFE_BUFFERS` or
`UNSAFE_TODO`.

**Why.** The 1-argument constructor safely determines length and avoids manual
size accounting or unsafe pointer arithmetic. The 2-argument constructor is
marked `UNSAFE_BUFFER_USAGE`, requiring safety annotations and introducing
potential length-mismatch or out-of-bounds risks.

## Examples

Bad:

```cpp
// Bad: passing an explicit length to slice a string literal requires unsafe buffer annotations.
wsText = 0x00B7 + UNSAFE_TODO(WideStringView::Create(L"  ", 1));
ByteStringView view = UNSAFE_BUFFERS(ByteStringView("prefix_value", 6));
```

Good:

```cpp
// Good: use the exact string literal with the safe 1-argument constructor.
wsText = 0x00B7 + WideStringView(L" ");
ByteStringView view = ByteStringView("prefix");
```
