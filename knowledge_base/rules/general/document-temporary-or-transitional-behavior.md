---
name: pdfium/document-temporary-or-transitional-behavior
description: When introducing temporary workarounds, fallback shims, platform exclusions, or transitional APIs, document interim caveats and annotate declarations with an attributed removal TODO
rubric: readability
severity: nit
---

**Rule.** Annotate temporary workarounds, fallback shims, compiler- or
platform-specific exclusions, and transitional or deprecated APIs with an
attributed `// TODO(crbug.com/<id>): ...` or `// TODO(username): ...`. Clearly
document the condition, milestone, upstream fix, or caller migration plan under
which the workaround or legacy declaration should be revisited or removed.
Additionally, when introducing transitional APIs or modernizing legacy functions
during incremental migrations, explicitly document any temporary behavior or
performance deviations (such as interim copies) in the header declaration.

**Why.** Temporary workarounds, platform shims, and deprecated functions risk
turning into permanent technical debt if they lack an explicit revisit
condition, an owner, or a tracking bug reference. Furthermore, callers rely on
header declarations to understand ownership, semantics, and performance
characteristics; documenting interim caveats prevents hidden regressions while
bug-referenced TODOs ensure transitional code is tracked for cleanup rather than
orphaned.

## Examples

Bad:

```cpp
// Variant 1: Platform-specific workaround without tracking TODO
#if !defined(COMPILER_MSVC)
#define FX_MEMORY_USE_PA
#endif

// Variant 2: Transitional or deprecated APIs without caveat or removal TODO
DataVector<uint8_t> DetachBuffer();
std::unique_ptr<uint8_t, FxFreeDeleter> DetachBufferDeprecated();
int FXSYS_stricmp(const char* str1, const char* str2);
```

Good:

```cpp
// Variant 1: Attributed TODO with revisit or removal condition
// TODO(tsepez): Remove if/when PartitionAlloc supports MSVC.
#if !defined(COMPILER_MSVC)
#define FX_MEMORY_USE_PA
#endif

// Variant 2: Documented interim copy and bug-referenced removal TODO
// Temporarily does a copy; will move once the TODO below is addressed.
DataVector<uint8_t> DetachBuffer();
// TODO(crbug.com/pdfium/1872): Convert `m_pBuffer` to DataVector and delete.
std::unique_ptr<uint8_t, FxFreeDeleter> DetachBufferDeprecated();
// TODO(crbug.com/42270715): Remove once callers switch to string views.
int FXSYS_stricmp(const char* str1, const char* str2);
```
