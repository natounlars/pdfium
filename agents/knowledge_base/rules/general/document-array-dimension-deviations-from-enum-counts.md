---
name: pdfium/document-array-dimension-deviations-from-enum-counts
description: When sizing an array or lookup table with an offset from an enum count (e.g. kCount - 1), document why specific enumerators are excluded
rubric: readability
severity: should_fix
---

**Rule.** When declaring or refactoring a fixed-size array or lookup table whose
dimension is calculated with an offset from an enum count or total (such as
`kCount - 1`), retain or add an explanatory comment clarifying why specific enum
entries (such as artificial or sentinel values) are excluded.

**Why.** Array dimensions that deviate from their associated enum counts look
like off-by-one bugs or incomplete lookup tables to future maintainers unless
the exclusion of specific enum members is explicitly documented.

## Examples

Bad:

```cpp
constexpr const std::array<const char*, CPDF_AAction::kNumberOfActions - 1>
    kAATypes = {{
        "E",   // kCursorEnter
        // ...
    }};
```

Good:

```cpp
// |kAATypes| should have one less element than enum AActionType due to
// |kDocumentOpen|, which is an artificial type.
constexpr const std::array<const char*, CPDF_AAction::kNumberOfActions - 1>
    kAATypes = {{
        "E",   // kCursorEnter
        // ...
    }};
```
