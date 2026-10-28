---
name: pdfium/use-type-aliases-for-complex-template-types
description: Define and use concise type aliases (`using`) for complex, nested, or class-template associated types instead of repeating full template instantiations
rubric: readability
severity: nit
---

**Rule.** Define concise type aliases (`using AliasName = ...;`) in PascalCase
when complex or nested template types (such as containers of GC handles, smart
pointers, or multi-dimensional collections) appear repeatedly across function
signatures or class declarations. Additionally, when a class template defines
member type aliases for associated template specializations or nested types
(such as `using StringView = StringViewTemplate<T>;`), use the member alias
consistently in member function return types, parameter lists, and expressions
instead of spelling out the full template instantiation.

**Why.** Repeating verbose, multi-level template types or full template
instantiations across method parameters, return types, and member declarations
creates visual clutter, increases repetitive boilerplate, and raises maintenance
overhead. Introducing concise type aliases clarifies intent, centralizes type
definitions, and streamlines future refactoring.

## Examples

Bad:

```cpp
// Bad: Verbose nested template types repeated across method declarations
bool ProcessKeepForSplit(
    CXFA_ContentLayoutProcessor* pChildProcessor,
    Result eRetValue,
    std::vector<cppgc::Persistent<CXFA_ContentLayoutItem>>&
        rgCurLineLayoutItem);

// Bad: Repeating full template specialization instead of existing member alias
template <typename T>
class StringPool {
 public:
  using StringView = StringViewTemplate<T>;

  StringViewTemplate<T> AsStringView() const {
    return StringViewTemplate<T>(raw_str(), GetLength());
  }
};
```

Good:

```cpp
// Good: Define a concise type alias for repeated container types
using ContentLayoutItemVector =
    std::vector<cppgc::Persistent<CXFA_ContentLayoutItem>>;

bool ProcessKeepForSplit(CXFA_ContentLayoutProcessor* pChildProcessor,
                         Result eRetValue,
                         ContentLayoutItemVector& rgCurLineLayoutItem);

// Good: Use the member type alias consistently in member functions
template <typename T>
class StringPool {
 public:
  using StringView = StringViewTemplate<T>;

  StringView AsStringView() const {
    return StringView(raw_str(), GetLength());
  }
};
```
