---
name: pdfium/prefer-if-defined-over-ifdef
description: 'When writing conditional compilation checks, prefer #if defined(...) and #if !defined(...) over #ifdef and #ifndef, and use matching // defined(...) comments on #endif'
rubric: readability
severity: should_fix
---

**Rule.** Prefer `#if defined(...)` and `#if !defined(...)` over `#ifdef` and
`#ifndef` for conditional compilation and build/feature flag checks (such as
`PDF_USE_SKIA`, `PDF_ENABLE_V8`, or `PDF_ENABLE_XFA`). Reserve `#ifndef`
exclusively for standard header file include guards (e.g., `#ifndef
PATH_TO_FILE_H_`). When adding trailing comments to closing `#endif` directives,
use the matching `#endif // defined(...)` or `#endif // !defined(...)` syntax.

**Why.** Using `#if defined(...)` and `#if !defined(...)` maintains uniform
preprocessor style across the codebase, reserves `#ifndef` specifically for file
include guards, easily scales to compound boolean expressions (`&&`, `||`)
without refactoring directive syntax, and keeps closing `#endif` annotations
unambiguous.

## Examples

Bad:

```cpp
#ifdef PDF_ENABLE_SKIA
pScreen->PreMultiply();
#endif  // PDF_ENABLE_SKIA

#ifndef PDF_ENABLE_V8
void FallbackWithoutV8();
#endif
```

Good:

```cpp
#if defined(PDF_ENABLE_SKIA)
pScreen->PreMultiply();
#endif  // defined(PDF_ENABLE_SKIA)

#if !defined(PDF_ENABLE_V8)
void FallbackWithoutV8();
#endif  // !defined(PDF_ENABLE_V8)
```
