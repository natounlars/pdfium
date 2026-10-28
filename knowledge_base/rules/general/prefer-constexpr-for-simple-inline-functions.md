---
name: pdfium/prefer-constexpr-for-simple-inline-functions
description: When defining simple stateless helper functions, pure predicates, or inline operator overloads, declare them constexpr rather than plain inline or non-constexpr.
rubric: readability
severity: nit
---

**Rule.** When defining simple, stateless helper functions, pure predicates,
accessors, or operator overloads (in header files or unnamed namespaces) that
can be evaluated at compile time, declare them `constexpr` rather than plain
`inline` or non-constexpr functions. In C++, `constexpr` on functions implicitly
implies `inline` while additionally enabling use in constant expressions.

**Why.** Declaring stateless helper functions and operators `constexpr`
documents function purity (absence of side effects), enables compile-time
evaluation in static constants or template arguments, and assists compiler
optimizations. Because `constexpr` implicitly confers `inline` semantics on
functions, specifying redundant `inline` is unnecessary.

## Examples

Bad:

```cpp
// Header: Redundant 'inline' where 'constexpr' allows compile-time evaluation.
inline RenderCapsFlag operator|(RenderCapsFlag a, RenderCapsFlag b) {
  return static_cast<RenderCapsFlag>(static_cast<int>(a) | static_cast<int>(b));
}

namespace {

// Anonymous namespace: Pure helper left as non-constexpr.
bool IsLatinWord(uint32_t unicode) {
  return unicode != 0x20 && unicode <= 0x28FF;
}

uint32_t ClampAlpha(uint32_t alpha) {
  return alpha > 255 ? 255 : alpha;
}

}  // namespace
```

Good:

```cpp
// Header: Marked 'constexpr' (implicitly inline and usable at compile time).
constexpr RenderCapsFlag operator|(RenderCapsFlag a, RenderCapsFlag b) {
  return static_cast<RenderCapsFlag>(static_cast<int>(a) | static_cast<int>(b));
}

namespace {

// Anonymous namespace: Marked 'constexpr' to document purity and allow compile-time use.
constexpr bool IsLatinWord(uint32_t unicode) {
  return unicode != 0x20 && unicode <= 0x28FF;
}

constexpr uint32_t ClampAlpha(uint32_t alpha) {
  return alpha > 255 ? 255 : alpha;
}

}  // namespace
```
