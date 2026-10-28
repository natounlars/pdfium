---
name: pdfium/scope-class-internal-helpers-in-private-section
description: When declaring class-internal helper types, custom smart-pointer deleters, or type aliases in headers, scope them inside the class's private section instead of at namespace scope
rubric: readability
severity: should_fix
---

**Rule.** When defining helper structs, custom std::unique_ptr deleters, or type
aliases that are only used internally by a specific class in a header, declare
them inside the class's private: section rather than at global or namespace
scope. If a helper is needed across multiple classes in the same translation
unit, define it in the .cc file's unnamed namespace instead.

**Why.** Declaring internal helper types, custom deleters, and aliases at
namespace scope in a header pollutes the namespace of every translation unit
including that header and increases the risk of name collisions. Nesting them
within the class declaration under private: encapsulates implementation details
and keeps the header clean.

## Examples

Bad:

```cpp
// In header file at namespace scope:
struct UBiDiDeleter {
  void operator()(UBiDi* bidi) const;
};
using ScopedUBiDi = std::unique_ptr<UBiDi, UBiDiDeleter>;

class CFX_BidiResolver {
 public:
  // ...
 private:
  ScopedUBiDi paragraph_bidi_;
};
```

Good:

```cpp
// In header file encapsulated inside class:
class CFX_BidiResolver {
 public:
  // ...
 private:
  struct UBiDiDeleter {
    void operator()(UBiDi* bidi) const;
  };
  using ScopedUBiDi = std::unique_ptr<UBiDi, UBiDiDeleter>;

  ScopedUBiDi paragraph_bidi_;
};
```
