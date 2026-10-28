---
name: pdfium/avoid-unused-or-speculative-enum-values
description: When defining or modifying enums or enum classes, omit unused, speculative, or sentinel count enumerators (e.g. kCount, kVariantsCount) that break switch exhaustiveness
rubric: readability
severity: should_fix
---

**Rule.** Do not introduce unused, speculative, or unhandled enumerators, or
unreferenced count sentinels (such as `kCount`, `kNumItems`, or
`kVariantsCount`), when defining or extending `enum` or `enum class` types.
Declare only enumerators that are actively needed and handled by the
implementation unless count sentinels are explicitly required by indexing logic
or metric ranges.

**Why.** Speculative or unused enumerators and unreferenced count sentinels
create dead code, mislead maintainers about supported states, and break compiler
switch exhaustiveness checks—forcing callers to write redundant default branches
or dead switch cases for states that never occur at runtime.

## Examples

Bad:

```cpp
// Bad: kNeutral is speculative and unused in the implementation.
enum class CPVT_WordDirection {
  kLeftToRight = 1,
  kRightToLeft = -1,
  kNeutral = 0,  // Speculative, unused.
};

// Bad: kVariantsCount is unreferenced and breaks switch exhaustiveness.
enum class RendererType {
  kAgg = 0,
#if defined(_SKIA_SUPPORT_)
  kSkia = 1,
#endif
#if defined(_SKIA_SUPPORT_PATHS_)
  kSkiaPaths = 2,
#endif
  kVariantsCount = 3,
};
```

Good:

```cpp
// Good: Declare only enumerators that are actively needed and handled.
enum class CPVT_WordDirection {
  kLeftToRight = 1,
  kRightToLeft = -1,
};

// Good: Omit unused count enumerators to keep switch exhaustiveness intact.
enum class RendererType {
  kAgg = 0,
#if defined(_SKIA_SUPPORT_)
  kSkia = 1,
#endif
#if defined(_SKIA_SUPPORT_PATHS_)
  kSkiaPaths = 2,
#endif
};
```
