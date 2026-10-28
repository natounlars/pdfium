---
name: pdfium/name-getters-to-match-returned-aggregate-type
description: When declaring or defining getter functions that return an aggregate struct or info object, name the getter to match the returned type
rubric: readability
severity: should_fix
---

**Rule.** When declaring or defining a getter function that returns a struct,
info object, or aggregate data type (e.g., `FontStyleInfo`), name the getter to
match the returned type or concept (e.g., `GetFontStyleInfo()`). Avoid
abbreviated, truncated, or vague getter names (e.g., `GetStyle()`) that omit key
qualifiers from the returned aggregate type.

**Why.** Matching the getter name to the returned aggregate struct type
establishes clear and consistent naming conventions across the codebase, avoids
ambiguity about the scope of data being queried, and helps callers understand
what aggregate concept is returned without looking up the type definition.

## Examples

Bad:

```cpp
struct FontStyleInfo {
  uint32_t weight;
  bool is_italic;
};

// Bad: Vague or truncated name that does not reflect the returned aggregate type.
FontStyleInfo GetStyle(const RetainPtr<CFX_Face>& face);
```

Good:

```cpp
struct FontStyleInfo {
  uint32_t weight;
  bool is_italic;
};

// Good: Getter name explicitly matches the returned aggregate struct type.
FontStyleInfo GetFontStyleInfo(const RetainPtr<CFX_Face>& face);
```
