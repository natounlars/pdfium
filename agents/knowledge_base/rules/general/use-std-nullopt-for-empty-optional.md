---
name: pdfium/use-std-nullopt-for-empty-optional
description: When passing or returning an empty std::optional value, explicitly use std::nullopt instead of empty braces or default constructor syntax
rubric: readability
severity: nit
---

**Rule.** When passing, returning, or initializing an empty std::optional value,
explicitly use std::nullopt instead of empty braces {} or default constructor
syntax. Avoid passing {} or std::optional<T>() where an optional is expected, as
std::nullopt unambiguously signals the absence of a value rather than default
construction of the underlying type.

**Why.** Explicitly using std::nullopt clearly conveys the intentional absence
of an optional value at call and return sites. Using empty braces {} is
ambiguous because it can be misread as default-constructing the underlying
wrapped type (such as an empty span, container, or struct) and obscures
parameter types in function calls.

## Examples

Bad:

```cpp
// Passing {} to an optional parameter:
Revision6_Hash(password, pdfium::span(digest).first<8u>(), {},
               pdfium::span(digest1).first<32u>());

// Returning {} from an optional-returning helper:
std::optional<size_t> FindIndex(ByteStringView text) {
  if (text.IsEmpty()) {
    return {};
  }
  return 0;
}
```

Good:

```cpp
// Explicit std::nullopt for optional parameter:
Revision6_Hash(password, pdfium::span(digest).first<8u>(), std::nullopt,
               pdfium::span(digest1).first<32u>());

// Explicit std::nullopt return:
std::optional<size_t> FindIndex(ByteStringView text) {
  if (text.IsEmpty()) {
    return std::nullopt;
  }
  return 0;
}
```
