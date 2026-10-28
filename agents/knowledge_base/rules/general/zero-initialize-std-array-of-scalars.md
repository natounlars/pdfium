---
name: pdfium/zero-initialize-std-array-of-scalars
description: When declaring std::array member variables or local variables of scalar or primitive types, initialize them with = {} to prevent uninitialized memory reads.
rubric: readability
severity: should_fix
---

**Rule.** When declaring std::array member variables or local variables of
primitive or scalar types (such as float, int, size_t, or bool), initialize them
with `= {}` in their declaration. Default initialization of std::array with
scalar types leaves elements uninitialized with indeterminate values.

**Why.** std::array<T, N> is an aggregate type whose default construction does
not initialize scalar or fundamental element types. Leaving scalar std::array
members or local variables uninitialized leads to indeterminate memory reads and
undefined behavior.

## Examples

Bad:

```cpp
class ColorProfile {
  // BAD: float elements in std::array remain uninitialized with indeterminate values.
  std::array<float, 3> rgb_min_;
  std::array<float, 3> rgb_max_;
};

void Process() {
  // BAD: local std::array elements are uninitialized.
  std::array<int, 4> indices;
}
```

Good:

```cpp
class ColorProfile {
  // GOOD: '= {}' ensures all scalar elements are value-initialized to zero.
  std::array<float, 3> rgb_min_ = {};
  std::array<float, 3> rgb_max_ = {};
};

void Process() {
  // GOOD: '= {}' zero-initializes all local array elements.
  std::array<int, 4> indices = {};
}
```
