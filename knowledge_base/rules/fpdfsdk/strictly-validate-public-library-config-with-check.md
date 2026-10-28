---
name: pdfium/fpdfsdk/strictly-validate-public-library-config-with-check
description: When processing public library configuration options, strictly validate enum settings, prerequisites, and build-branch invariants with CHECK rather than silently falling back
rubric: correctness
severity: should_fix
---

**Rule.** When processing embedder configuration parameters and public library
configuration structs (such as `FPDF_LIBRARY_CONFIG` in
`FPDF_InitLibraryWithConfig`), strictly validate all caller-supplied enum
options, dependent feature prerequisites, and valid enum combinations using
`CHECK()`, `CHECK_EQ()`, or `CHECK_NE()` assertions rather than silently falling
back to defaults. Additionally, when configuration options are guarded by
conditional build macros (`#if defined(...)`), ensure alternate `#else` branches
explicitly assert with `CHECK()` that unsupported options were not supplied in
that build configuration.

**Why.** Silently ignoring invalid enum values, unsupported build options, or
incompatible feature combinations (such as requesting
`FPDF_FONTBACKENDTYPE_FONTATIONS` without `FPDF_RENDERERTYPE_SKIA`) hides
embedder configuration bugs and can lead to unexpected runtime behavior or
silent fallback to unintended backends. Explicit `CHECK` assertions fail fast
across all build paths and ensure caller configuration contracts are strictly
enforced.

## Examples

Bad:

```cpp
// Bad: Silently falling back on unsupported build options or incompatible prerequisites.
#if defined(PDF_USE_SKIA)
  if (config && config->version >= 4) {
    if (config->m_RendererType == FPDF_RENDERERTYPE_AGG ||
        config->m_RendererType == FPDF_RENDERERTYPE_SKIA) {
      renderer_type =
          static_cast<CFX_GEModule::RendererType>(config->m_RendererType);
    }
  }
#endif

if (config && config->version >= 5 &&
    config->m_RendererType == FPDF_RENDERERTYPE_SKIA &&
    config->m_FontLibraryType == FPDF_FONTBACKENDTYPE_FONTATIONS) {
  backend = CFX_FontMgr::FontBackend::kFontations;
}
```

Good:

```cpp
// Good: Assert unsupported build options in #else and validate enum prerequisites with CHECK.
#if defined(PDF_USE_SKIA)
  if (config && config->version >= 4) {
    if (config->m_RendererType == FPDF_RENDERERTYPE_AGG ||
        config->m_RendererType == FPDF_RENDERERTYPE_SKIA) {
      renderer_type =
          static_cast<CFX_GEModule::RendererType>(config->m_RendererType);
    }
  }
#else
  // AGG-only builds should always specify `FPDF_RENDERERTYPE_AGG`.
  CHECK_EQ(config->m_RendererType, FPDF_RENDERERTYPE_AGG);
#endif

if (config && config->version >= 5 &&
    config->m_FontLibraryType != FPDF_FONTBACKENDTYPE_FREETYPE) {
  CHECK_EQ(config->m_FontLibraryType, FPDF_FONTBACKENDTYPE_FONTATIONS);
  CHECK_EQ(config->m_RendererType, FPDF_RENDERERTYPE_SKIA);
  backend = CFX_FontMgr::FontBackend::kFontations;
}
```
