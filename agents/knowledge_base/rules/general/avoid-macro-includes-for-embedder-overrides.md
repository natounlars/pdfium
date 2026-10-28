---
name: pdfium/avoid-macro-includes-for-embedder-overrides
description: 'When allowing embedders to customize implementations, declare extern functions and GN dependencies instead of using macro-based #include directives'
rubric: design
severity: should_fix
---

**Rule.** Do not use computed or macro-based #include directives (such as
#include MACRO_HEADER) or preprocessor aliases to let embedders customize
internal implementations. When embedders need to inject custom behavior, declare
an extern function interface and accept an embedder-provided GN target
dependency instead.

**Why.** Computed #include directives break static header scanners and remote
execution tools (such as Siso) and obscure GN dependency tracking. Using extern
function declarations backed by optional GN dependencies provides clean build
decoupling and allows embedders to inject implementations without preprocessor
hacks.

## Examples

Bad:

```cpp
// Anti-pattern: Preprocessor macro include injection
#if defined(PDF_SKIA_FONT_MANAGER_HEADER)
#include PDF_SKIA_FONT_MANAGER_HEADER
#else
#include "third_party/skia/include/ports/SkFontMgr_empty.h"
#endif

#if !defined(PDF_SKIA_FONT_MANAGER)
#define PDF_SKIA_FONT_MANAGER SkFontMgr_New_Custom_Empty
#endif
```

Good:

```cpp
// Idiomatic: Declare extern interface and link via GN target
#if defined(PDF_USE_SKIA)
extern sk_sp<SkFontMgr> pdfium_skia_custom_font_manager();
#endif

sk_sp<SkFontMgr> CreateSkiaFontManagerFallback(...) {
#if defined(PDF_USE_SKIA_CUSTOM_FONT_MANAGER)
  return pdfium_skia_custom_font_manager();
#else
  return SkFontMgr_New_Custom_Empty();
#endif
}
```
