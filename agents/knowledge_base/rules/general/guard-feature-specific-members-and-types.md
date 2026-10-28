---
name: pdfium/guard-feature-specific-members-and-types
description: When declaring platform- or feature-specific class methods, members, or types, guard them with `#if BUILDFLAG(...)` or preprocessor flags and group conditional members by section
rubric: correctness
severity: blocking
---

**Rule.** When declaring or refactoring class methods, member variables, helper
types, or enums used exclusively by conditionally compiled platforms or features
(such as `BUILDFLAG(IS_MAC)`, `PDF_USE_SKIA`, or `PDF_ENABLE_V8`), wrap their
declarations and definitions with matching `#if BUILDFLAG(...)` or `#if
defined(...)` preprocessor build flags rather than declaring them
unconditionally or providing empty no-op stubs. When adding platform- or
feature-conditional members to class declarations, group conditional methods in
the methods section and conditional fields in the data members
section—integrating into existing conditional blocks where available—instead of
interleaving methods and fields. Provide unconditionally callable fallback query
helpers when shared code needs to inspect capabilities across configurations.

**Why.** Declaring platform- or feature-exclusive members unconditionally or
using no-op stubs inflates class size, pollutes class interfaces on unsupported
configurations, introduces dead code and unused-member warnings, and risks
breaking non-feature or other platform builds. Interleaving conditional methods
and member variables violates class layout conventions and creates redundant
preprocessor blocks that reduce readability.

## Examples

Bad:

```cpp
// Bad: Interleaving conditional methods and fields, or adding empty stubs
class CFGAS_FontMgr {
 private:
#if !BUILDFLAG(IS_WIN)
  void EnsureFontsEnumerated();
  bool fonts_enumerated_ = false;
#endif  // !BUILDFLAG(IS_WIN)
};

// Bad: Unconditional declaration with empty stub implementation on Windows
void CFGAS_FontMgr::EnsureFontsEnumerated() {}

// Bad: Unconditionally declaring feature-specific methods
class CFX_RenderDevice {
 public:
  SkCanvas* GetSkiaCanvas();  // Unconditional Skia API in non-Skia builds
};
```

Good:

```cpp
// Good: Group conditional methods and fields into separate sections
class CFGAS_FontMgr {
 private:
#if BUILDFLAG(IS_WIN)
  // Windows-specific methods...
#else
  void EnsureFontsEnumerated();
#endif  // BUILDFLAG(IS_WIN)

  // Member variables...
#if BUILDFLAG(IS_WIN)
  // Windows-specific fields...
#else
  bool fonts_enumerated_ = false;
#endif  // BUILDFLAG(IS_WIN)
};

// Good: Guard feature-specific types and methods behind matching flags
class CFX_RenderDevice {
 public:
#if defined(PDF_USE_SKIA)
  SkCanvas* GetSkiaCanvas();
#endif
};
```
