---
name: pdfium/cast-size-to-int-for-printf-precision
description: When specifying dynamic precision in printf format strings like %.*s, cast size_t lengths to int with static_cast<int> rather than using to_underlying
rubric: correctness
severity: should_fix
---

**Rule.** When specifying dynamic string or buffer lengths using the `.*`
precision directive in printf-style format strings (such as `%.*s`), explicitly
cast `size_t` values to `int` using `static_cast<int>`. Do not use
`to_underlying()`, which is strictly reserved for converting enumeration types
to their underlying integer type.

**Why.** In printf-family format strings, the `.*` dynamic precision specifier
expects an argument of type `int`; passing an uncast `size_t` causes format
specifier mismatches and undefined behavior in variadic calls across 64-bit
architectures. `to_underlying()` (or `fxcrt::to_underlying()`) is defined only
for enum types and is ill-formed or meaningless on non-enum integer types.

## Examples

Bad:

```cpp
// Bad: to_underlying is for enums, and size_t mismatches the '.*' int specifier.
printf("%.*s", fxcrt::to_underlying(storage.size()), storage.data());
```

Good:

```cpp
// Good: static_cast<int> matches the '.*' precision specifier expectation.
printf("%.*s", static_cast<int>(storage.size()), storage.data());
```
