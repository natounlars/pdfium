---
name: pdfium/avoid-off-by-one-in-overflow-bounds-checks
description: When asserting that an integer can be incremented without overflow, use CHECK_LT(x, max) or CHECK_LE(x, max - 1) instead of CHECK_LT(x, max - 1)
rubric: correctness
severity: should_fix
---

**Rule.** When asserting or checking that an integer value can be incremented
without exceeding an upper bound (such as std::numeric_limits<T>::max()), use
strict inequality against the maximum (CHECK_LT(x, max) or x < max) or
non-strict inequality against the decremented maximum (CHECK_LE(x, max - 1) or x
<= max - 1). Do not combine strict inequality with max - 1 (e.g. CHECK_LT(x, max
- 1)), which creates an off-by-one error by rejecting valid boundary values like
x == max - 1.

**Why.** x < max already guarantees x + 1 <= max for integer types. Combining
strict less-than with max - 1 conflates strict and non-strict bounds,
prematurely rejecting the valid maximum input value x == max - 1.

## Examples

Bad:

```cpp
// Off-by-one: rejects char_count == std::numeric_limits<int>::max() - 1.
CHECK_LT(char_count, std::numeric_limits<int>::max() - 1);
pdfium::span<unsigned short> result_span =
    UNSAFE_BUFFERS(pdfium::make_span(result, char_count + 1));
```

Good:

```cpp
// Correct: char_count < max guarantees char_count + 1 <= max without overflow.
CHECK_LT(char_count, std::numeric_limits<int>::max());
pdfium::span<unsigned short> result_span =
    UNSAFE_BUFFERS(pdfium::make_span(result, char_count + 1));
```
