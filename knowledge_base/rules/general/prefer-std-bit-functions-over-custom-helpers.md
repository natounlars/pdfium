---
name: pdfium/prefer-std-bit-functions-over-custom-helpers
description: When performing bit-manipulation checks or operations such as power-of-two validation, use standard C++20 <bit> utilities like std::has_single_bit instead of custom helpers
rubric: readability
severity: should_fix
---

**Rule.** Use standard C++20 <bit> library functions (such as
std::has_single_bit, std::countl_zero, std::popcount, and std::bit_width)
directly for bit-manipulation checks and bit twiddling rather than defining
custom helper functions or macros.

**Why.** Standard <bit> utilities are well-tested, constexpr,
architecture-optimized, and express bit-manipulation semantics idiomatically
across Chromium and standard C++ code without redundant helper boilerplate.

## Examples

Bad:

```cpp
template <typename T>
constexpr inline bool IsPowerOfTwo(T value) {
  return value > 0 && (value & (value - 1)) == 0;
}

DCHECK(IsPowerOfTwo(alignment));
```

Good:

```cpp
#include <bit>

DCHECK(std::has_single_bit(alignment));
```
