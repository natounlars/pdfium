---
name: pdfium/order-compound-preprocessor-guard-terms-consistently
description: 'When combining multiple build flags or feature macros in #if or #elif directives, order compound conditional operands consistently across files, declarations, and definitions'
rubric: readability
severity: should_fix
---

**Rule.** When combining multiple preprocessor macros, build flags, or platform
checks in compound `#if` or `#elif` directives (`||` or `&&`), order the
conditional operands consistently with established codebase conventions and
across related declarations, definitions, and sibling methods. Avoid permuting
or inverting the order of terms (such as `defined(...)` or `BUILDFLAG(...)`)
across files or between a header declaration and its corresponding source
definition.

**Why.** Maintaining consistent operand ordering in compound preprocessor
expressions ensures codebase uniformity, makes repository-wide grepping,
refactoring, and maintenance of build flags reliable, and avoids confusion over
whether matching build configurations are applied across declarations and
definitions.

## Examples

Bad:

```cpp
// Sibling declarations / header vs definition inconsistency:
#if defined(PDF_ENABLE_XFA) || BUILDFLAG(IS_ANDROID) || BUILDFLAG(IS_LINUX)
size_t GetGlyphWidth(uint32_t glyph_index) const;
#endif

#if BUILDFLAG(IS_ANDROID) || BUILDFLAG(IS_LINUX) || defined(PDF_ENABLE_XFA)
std::optional<std::array<uint8_t, 2>> GetOs2Panose();
#endif

// Inconsistent operand order across files:
#if defined(_SKIA_SUPPORT_PATHS_) || defined(_SKIA_SUPPORT_)
pDevice->Flush(true);
#endif
```

Good:

```cpp
// Sibling declarations / header vs definition inconsistency resolved:
#if defined(PDF_ENABLE_XFA) || BUILDFLAG(IS_ANDROID) || BUILDFLAG(IS_LINUX)
size_t GetGlyphWidth(uint32_t glyph_index) const;
#endif

#if defined(PDF_ENABLE_XFA) || BUILDFLAG(IS_ANDROID) || BUILDFLAG(IS_LINUX)
std::optional<std::array<uint8_t, 2>> GetOs2Panose();
#endif

// Consistent operand order across files matching codebase conventions:
#if defined(_SKIA_SUPPORT_) || defined(_SKIA_SUPPORT_PATHS_)
pDevice->Flush(true);
#endif
```
