---
name: pdfium/avoid-redundant-zero-check-with-has-single-bit
description: When checking whether an unsigned integer is a power of two with std::has_single_bit, omit redundant zero checks like x > 0 or x != 0
rubric: readability
severity: nit
---

**Rule.** Do not add redundant `x > 0` or `x != 0` guards when calling
`std::has_single_bit()`, as `std::has_single_bit(0)` is defined to return
`false`. Pass the value directly to `std::has_single_bit()`.

**Why.** Unlike legacy bitwise expressions like `(x & (x - 1)) == 0` which
evaluated to true for 0 and required an explicit non-zero guard, C++20's
`std::has_single_bit()` natively returns false for 0. Adding explicit zero
checks introduces unnecessary branching and code clutter.

## Examples

Bad:

```cpp
bool IsPowerOfTwo(size_t value) {
  return value > 0 && std::has_single_bit(value);
}
```

Good:

```cpp
bool IsPowerOfTwo(size_t value) {
  return std::has_single_bit(value);
}
```
