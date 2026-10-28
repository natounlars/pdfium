---
name: pdfium/name-enums-after-concrete-entities
description: When defining enums or configuration types, name them after the concrete entity being configured rather than using ambiguous qualifiers like Base
rubric: readability
severity: should_fix
---

**Rule.** When defining `enum`, `enum class`, or configuration types, use
explicit and descriptive entity names (such as `ParagraphDirection`) rather than
ambiguous prefixes or qualifiers like `Base` (such as `BaseDirection`). Specify
the exact entity, property, or context being represented to keep types
self-documenting and avoid confusion with inheritance base classes or baseline
metrics.

**Why.** Ambiguous qualifiers such as `Base` in type names create confusion at
call sites, as readers may misinterpret them as OOP base classes, baseline
alignments, or foundational modes. Explicit entity names clearly communicate
what concept is being configured without requiring inspection of enum values or
usage sites.

## Examples

Bad:

```cpp
// Ambiguous prefix 'Base' could imply an OOP base class or baseline alignment.
enum class BaseDirection {
  kAuto,
  kLeftToRight,
  kRightToLeft,
};

void SetDirection(BaseDirection direction);
```

Good:

```cpp
// Explicit entity name clarifies the scope and meaning.
enum class ParagraphDirection {
  kAuto,
  kLeftToRight,
  kRightToLeft,
};

void SetDirection(ParagraphDirection direction);
```
