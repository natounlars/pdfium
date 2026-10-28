---
name: pdfium/avoid-redundant-nested-preprocessor-guards
description: 'When writing conditionally compiled code, avoid wrapping inner statements in preprocessor guards like #if or BUILDFLAG if the enclosing block already shares that condition'
rubric: readability
severity: nit
---

**Rule.** Do not nest redundant preprocessor conditional guards (such as `#if`,
`#ifdef`, or `#if BUILDFLAG(...)`) around statements or expressions when the
enclosing function, method, or section is already guarded by the exact same
condition. Rely on the outer conditional block instead of re-checking the macro.

**Why.** Duplicate nested preprocessor guards introduce unnecessary boilerplate
and visual clutter without altering compilation semantics. Relying on the
enclosing conditional compilation scope keeps the code clean and easier to
maintain.

## Examples

Bad:

```cpp
#if defined(PDF_USE_SKIA)
void CFX_GlyphCache::InitializeGlobals(FontBackend backend) {
  CHECK(!g_fontmgr);
#if defined(PDF_USE_SKIA)
  g_font_backend = backend;
#endif
}
#endif  // defined(PDF_USE_SKIA)
```

Good:

```cpp
#if defined(PDF_USE_SKIA)
void CFX_GlyphCache::InitializeGlobals(FontBackend backend) {
  CHECK(!g_fontmgr);
  g_font_backend = backend;
}
#endif  // defined(PDF_USE_SKIA)
```
