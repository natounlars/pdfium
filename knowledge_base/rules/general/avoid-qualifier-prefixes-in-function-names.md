---
name: pdfium/avoid-qualifier-prefixes-in-function-names
description: When naming C++ functions, do not prefix identifiers with language specifiers or qualifiers like Constexpr; name functions descriptively after their operation.
rubric: readability
severity: should_fix
---

**Rule.** Do not encode language keywords, specifiers, or evaluation contexts
such as Constexpr, Static, or Inline into function names. Name functions
descriptively based on their operation or behavior (e.g.,
HashNormalizeFontName() rather than ConstexprNormalizeFontName()), relying on
the constexpr keyword to convey compile-time evaluation capability.

**Why.** Embedding language qualifiers or compile-time specifiers in function
names is redundant with language keywords and violates standard naming
conventions. It also creates maintenance churn if a function's evaluation
context changes or if callers invoke it at runtime.

## Examples

Bad:

```cpp
// Redundant 'Constexpr' qualifier prefix in function name.
constexpr uint32_t ConstexprNormalizeFontName(const char* family) {
  return HashString(family);
}
```

Good:

```cpp
// Named descriptively after its operation; 'constexpr' expresses evaluation context.
constexpr uint32_t HashNormalizeFontName(const char* family) {
  return HashString(family);
}
```
