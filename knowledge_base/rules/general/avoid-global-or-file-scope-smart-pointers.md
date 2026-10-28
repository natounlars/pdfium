---
name: pdfium/avoid-global-or-file-scope-smart-pointers
description: When managing global singletons or file-scope state, avoid NoDestructor and smart pointers; use nullptr-initialized raw pointers with InitializeGlobals() and DestroyGlobals()
rubric: design
severity: should_fix
---

**Rule.** Do not use pdfium::base::NoDestructor or declare global,
namespace-scope, or static file-scope smart pointers (such as sk_sp<T>,
RetainPtr<T>, or std::unique_ptr<T>) for process-level state or singletons.
Instead, declare a raw pointer initialized to nullptr (e.g., T* g_ptr =
nullptr;) and manage its lifecycle explicitly via InitializeGlobals() and
DestroyGlobals() functions hooked into library initialization and teardown
(FPDF_InitLibraryWithConfig() and FPDF_DestroyLibrary()).

**Why.** PDFium has an active migration to eliminate NoDestructor
(crbug.com/pdfium/1876) so embedders can cleanly re-initialize and destroy the
library without leaking resources. In addition, global smart pointers generate
dynamic static initializers and exit-time destructors, increasing startup
overhead and risking destruction-order bugs.

## Examples

Bad:

```cpp
// Bad: Using NoDestructor or static smart pointers for global singletons
static pdfium::base::NoDestructor<sk_sp<SkFontMgr>> g_fontmgr(
    SkFontMgr_New_Custom_Empty());

namespace {
RetainPtr<CFX_GlyphCache> g_glyph_cache;
}  // namespace
```

Good:

```cpp
// Good: Raw pointer initialized to nullptr, managed via explicit lifecycle hooks
namespace {
SkFontMgr* g_fontmgr = nullptr;
CFX_GlyphCache* g_glyph_cache = nullptr;
}  // namespace

void CFX_GlyphCache::InitializeGlobals() {
  CHECK(!g_fontmgr);
  g_fontmgr = SkFontMgr_New_Custom_Empty().release();
}

void CFX_GlyphCache::DestroyGlobals() {
  CHECK(g_fontmgr);
  delete g_fontmgr;
  g_fontmgr = nullptr;
}
```
