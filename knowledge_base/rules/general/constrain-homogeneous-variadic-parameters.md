---
name: pdfium/constrain-homogeneous-variadic-parameters
description: When defining variadic functions or constructors intended for a specific type, constrain parameter packs using std::same_as<T>... instead of unconstrained typename...
rubric: readability
severity: should_fix
---

**Rule.** When writing variadic constructors, functions, or helpers intended to
accept only arguments of a specific type T, constrain the variadic parameter
pack using `std::same_as<T>... Args` (or `requires (std::same_as<T, Args> &&
...)`). Do not leave the pack unconstrained with `typename... Args` when
arguments must not deduce distinct or incompatible types.

**Why.** Unconstrained variadic templates (`typename... Args`) deduce each
argument type independently, allowing callers to inadvertently pass mismatched
types, implicit conversions, or unintended constants. Constraining with
`std::same_as<T>...` enforces homogeneous types at compile time and produces
clear constraint-failure diagnostics.

## Examples

Bad:

```cpp
template <typename... Es>
constexpr Mask(E e1, Es... es)
    : val_((static_cast<UnderlyingType>(e1) | ... |
            static_cast<UnderlyingType>(es))) {}
```

Good:

```cpp
template <std::same_as<E>... Args>
constexpr Mask(E first, Args... rest)
    : val_((static_cast<UnderlyingType>(first) | ... |
            static_cast<UnderlyingType>(rest))) {}
```
