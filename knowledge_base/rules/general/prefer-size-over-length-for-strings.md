---
name: pdfium/prefer-size-over-length-for-strings
description: When querying or checking the length of string types (std::string, std::string_view, ByteString, WideString), use .size() instead of .length() for container consistency.
rubric: readability
severity: nit
---

**Rule.** Use .size() instead of .length() when querying, comparing, or
calculating the character count or element count of string types, including
std::string, std::string_view, ByteString, and WideString.

**Why.** In C++, .size() and .length() have identical semantics on standard and
custom string classes (such as std::string, std::string_view, ByteString, and
WideString), but .size() is shorter and consistent with the standard STL
container interface used across the codebase.

## Examples

Bad:

```cpp
// Bad: using .length() on string types
pos += substr.length();
bytes.reserve(hex.length() / 2);
for (size_t i = 0; i < str.length(); ++i) {
  ProcessChar(str[i]);
}
```

Good:

```cpp
// Good: using .size() on string types
pos += substr.size();
bytes.reserve(hex.size() / 2);
for (size_t i = 0; i < str.size(); ++i) {
  ProcessChar(str[i]);
}
```
