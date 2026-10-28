---
name: pdfium/prefer-bool-over-bespoke-two-value-enum
description: When representing binary state on a struct or class, prefer a boolean member over defining a bespoke two-value enum unless arithmetic, indexing, or extensibility requires enumerators
rubric: design
severity: should_fix
---

**Rule.** When representing a binary or two-state property on a class or struct
(such as direction, presence, or enabled state), use a simple bool member (e.g.,
is_rtl) rather than introducing a bespoke two-value enum or enum class, unless
distinct enumerators are actively needed for indexing, arithmetic, or planned
multi-state extensibility.

**Why.** Defining a bespoke two-value enum for a binary flag introduces
unnecessary type overhead, boilerplate, and abstraction without added safety
when a boolean member cleanly expresses the state.

## Examples

Bad:

```cpp
struct CPVT_WordInfo {
  enum class CPVT_WordDirection {
    kLeftToRight = 1,
    kRightToLeft = -1,
  };
  CPVT_WordDirection direction;
};
```

Good:

```cpp
struct CPVT_WordInfo {
  bool is_rtl = false;
};
```
