---
name: pdfium/prefer-overloads-over-variant-parameters
description: When designing functions accepting multiple types known statically at call sites, prefer function overloads or separate methods over std::variant parameters
rubric: design
severity: should_fix
---

**Rule.** Prefer defining function overloads or distinct helper methods over
accepting a std::variant parameter when callers pass statically known concrete
types. Avoid forcing callers to construct a variant or callees to perform
runtime std::holds_alternative or std::get branching when static type dispatch
is possible.

**Why.** Passing a std::variant parameter when callers know the concrete type at
compile time introduces unnecessary object wrapping, runtime branching, and
inspection boilerplate in both caller and callee. Overloaded functions leverage
compile-time type checking, improve readability, and eliminate runtime variant
dispatch overhead.

## Examples

Bad:

```cpp
// Bad: Forces caller to wrap values in a variant and callee to branch at runtime.
void InsertIntoMaps(uint32_t code,
                    std::variant<uint32_t, WideString> destcode) {
  if (std::holds_alternative<uint32_t>(destcode)) {
    InsertDirect(code, std::get<uint32_t>(destcode));
  } else {
    InsertMultiChar(code, std::get<WideString>(destcode));
  }
}
```

Good:

```cpp
// Good: Overloaded functions dispatch cleanly at compile time.
void InsertIntoMaps(uint32_t code, uint32_t destcode);
void InsertIntoMaps(uint32_t code, WideString destcode);
```
