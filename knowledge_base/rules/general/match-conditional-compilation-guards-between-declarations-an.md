---
name: pdfium/match-conditional-compilation-guards-between-declarations-an
description: When adding or modifying platform- or feature-specific APIs and sources, guard them behind build flags in BUILD.gn and matching preprocessor conditionals in C++
rubric: safety
severity: blocking
---

**Rule.** When a file, class, method, or member is only needed for specific
platform or feature configurations (such as defined(PDF_ENABLE_XFA) or
BUILDFLAG(IS_ANDROID)), guard source files in BUILD.gn with the corresponding
build argument (such as if (pdf_enable_xfa)) and guard declarations and
definitions with matching preprocessor directives in C++. Do not leave
configuration-specific files or declarations compiled unconditionally when they
have no callers in standard or minimal builds.

**Why.** Compiling configuration-specific files and APIs unconditionally bloats
binary size and exposes dead code or unsupported interfaces on minimal builds
(such as non-XFA builds). Leaving header declarations exposed without guarded
implementations risks undefined symbol link errors, while omitting GN build
guards includes unnecessary translation units in the build graph.

## Examples

Bad:

```cpp
// In core/fxge/BUILD.gn:
source_set("fxge") {
  sources = [
    "cfx_cttnametable.cpp",
    "cfx_cttnametable.h",
  ]
}

// In core/fxge/cfx_face.h:
// Anti-pattern: Unconditional declaration of XFA- or platform-specific methods
std::unique_ptr<CFX_CTTNameTable> ParseNameTable();
static RetainPtr<CFX_Face> NewFromSpanStream(
    CFX_FontMgr* font_mgr,
    const RetainPtr<CFX_ReadOnlySpanStream>& font_stream,
    uint32_t face_index);
```

Good:

```cpp
// In core/fxge/BUILD.gn:
source_set("fxge") {
  sources = [ ... ]
  if (pdf_enable_xfa) {
    sources += [
      "cfx_cttnametable.cpp",
      "cfx_cttnametable.h",
    ]
  }
}

// In core/fxge/cfx_face.h:
#if defined(PDF_ENABLE_XFA)
std::unique_ptr<CFX_CTTNameTable> ParseNameTable();
#endif

#if defined(PDF_ENABLE_XFA) || BUILDFLAG(IS_ANDROID)
static RetainPtr<CFX_Face> NewFromSpanStream(
    CFX_FontMgr* font_mgr,
    const RetainPtr<CFX_ReadOnlySpanStream>& font_stream,
    uint32_t face_index);
#endif
```
