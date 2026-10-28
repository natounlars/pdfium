---
name: pdfium/document-variant-alternatives
description: When defining or refactoring variant members or type aliases, add or preserve inline comments describing the role and usage of each alternative type
rubric: readability
severity: should_fix
---

**Rule.** When defining std::variant or absl::variant member variables or
refactoring separate fields into a variant, document each alternative with an
inline comment explaining its domain role and when it is used. Do not leave
bare, unannotated type alternatives whose semantic meaning is not obvious from
the type name alone.

**Why.** Refactoring distinct named member variables into a variant replaces
descriptive identifier names with generic types. Adding inline comments next to
each variant alternative clarifies the active state and domain meaning without
requiring readers to search all call sites.

## Examples

Bad:

```cpp
std::variant<std::monostate,
             std::vector<float>,
             std::unique_ptr<PatternValue>>
    color_data_;
```

Good:

```cpp
std::variant<std::monostate,
             std::vector<float>,             // Used for non-pattern colorspaces.
             std::unique_ptr<PatternValue>>  // Used for pattern colorspaces.
    color_data_;
```
