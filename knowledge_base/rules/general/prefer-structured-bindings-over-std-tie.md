---
name: pdfium/prefer-structured-bindings-over-std-tie
description: When unpacking multi-value return types such as pairs or tuples into local variables, use structured bindings instead of std::tie with standalone variable declarations
rubric: readability
severity: nit
---

**Rule.** Prefer C++17 structured bindings (e.g., `auto [a, b] = ...` or `const
auto& [a, b] = ...`) over declaring separate standalone variables and unpacking
multi-value return types (such as `std::pair` or `std::tuple`) using
`std::tie()`.

**Why.** Structured bindings initialize and unpack return values directly at the
declaration site in a single statement, eliminating uninitialized or
default-constructed boilerplate variables and unnecessary `std::tie()`
expressions.

## Examples

Bad:

```cpp
int alpha;
FX_COLORREF colorref;
std::tie(alpha, colorref) = ArgbToAlphaAndColorRef(color);
```

Good:

```cpp
auto [alpha, colorref] = ArgbToAlphaAndColorRef(color);
```
