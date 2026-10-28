---
name: pdfium/prefer-empty-braces-for-zero-initialization
description: When zero-initializing or resetting aggregate structs or containers like std::array, use empty braces ({}) instead of enumerating zero literals or calling std::fill
rubric: readability
severity: nit
---

**Rule.** Prefer empty braces (`= {}` or `{}`) when zero-initializing or
resetting aggregate structs, fixed-size arrays, or containers like `std::array`.
Avoid explicitly enumerating zero literals (such as `{0, 0, 0}` or `{0}`) and
avoid invoking `std::fill` or `std::ranges::fill(arr, 0)` when empty brace
value-initialization or assignment suffices.

**Why.** Empty braces concisely value-initialize all fields or elements to zero
or default values without redundant boilerplate, avoid unnecessary `<algorithm>`
header dependencies or algorithm calls, and remain resilient if struct fields or
container dimensions change.

## Examples

Bad:

```cpp
// Bad: Enumerating zero literals in aggregate initialization.
FX_RGB<int> result = {0, 0, 0};

// Bad: Calling std::ranges::fill or std::fill to zero-initialize or reset std::array.
std::array<uint32_t, 3> refs;
std::ranges::fill(refs, 0);

// ...
std::ranges::fill(refs, 0);
```

Good:

```cpp
// Good: Use empty braces for value-initialization.
FX_RGB<int> result = {};

// Good: Initialize with empty braces and reassign with {} to reset.
std::array<uint32_t, 3> refs = {};

// ...
refs = {};
```
