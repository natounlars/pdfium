---
name: pdfium/avoid-redundant-conditional-compilation-in-backend-files
description: When writing code inside backend- or platform-specific files conditionally compiled by BUILD.gn, omit redundant preprocessor feature or platform guards
rubric: readability
severity: nit
---

**Rule.** Do not wrap declarations, methods, or code in conditional compilation
guards (such as `#if defined(PDF_USE_SKIA)` or `#if BUILDFLAG(...)`) inside
backend-, feature-, or platform-specific source and header files (such as files
under `core/fxge/skia/` or platform directories). These files are already
conditionally included and compiled in `BUILD.gn` only when that configuration
is active.

**Why.** Files located in backend- or platform-specific directories are only
compiled or included when their respective GN build flags are enabled. Adding
preprocessor guards inside these dedicated files is redundant and introduces
unnecessary visual noise and boilerplate.

## Examples

Bad:

```cpp
// In core/fxge/skia/fx_skia_device.h (already guarded by pdf_use_skia in BUILD.gn)
#if defined(PDF_USE_SKIA)
bool RenderCapFillStrokePath() const override;
bool RenderCapShading() const override;
bool RenderCapPremultipliedAlpha() const override;
#endif
```

Good:

```cpp
// In core/fxge/skia/fx_skia_device.h
bool RenderCapFillStrokePath() const override;
bool RenderCapShading() const override;
bool RenderCapPremultipliedAlpha() const override;
```
