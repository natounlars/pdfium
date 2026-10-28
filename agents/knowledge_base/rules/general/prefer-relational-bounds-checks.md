---
name: pdfium/prefer-relational-bounds-checks
description: When bounds-checking raw pointers, iterators, or buffer offsets against an end limit, use relational comparisons (< or >=) instead of exact equality (!= or ==)
rubric: safety
severity: should_fix
---

**Rule.** When bounds-checking raw pointers, random-access iterators, or buffer
offsets against an end limit, prefer relational comparisons (`<` or `>=`) over
exact equality (`!=` or `==`).

**Why.** Exact equality comparisons (`!=` or `==`) only protect against buffer
overruns if the position advances exactly to the boundary. If pointer
arithmetic, variable-length steps, or lookaheads advance past the end pointer,
relational comparisons defensively guard against out-of-bounds access.

## Examples

Bad:

```cpp
const wchar_t* next = current_ + 1;
if (next != end_ && *next >= 0xdc00 && *next < 0xe000) {
  current_ += 2;
}
```

Good:

```cpp
const wchar_t* next = current_ + 1;
if (next < end_ && *next >= 0xdc00 && *next < 0xe000) {
  current_ += 2;
}
```
