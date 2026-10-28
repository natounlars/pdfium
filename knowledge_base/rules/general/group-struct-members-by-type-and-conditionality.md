---
name: pdfium/group-struct-members-by-type-and-conditionality
description: 'When declaring class or struct members, group fields by type and consolidate multiple platform- or feature-conditional declarations under unified #if BUILDFLAG(...) blocks'
rubric: readability
severity: nit
---

**Rule.** When declaring member variables, methods, or functions in a class,
struct, or header scope, group related fields of similar type and size together,
and consolidate multiple platform- or feature-specific declarations sharing the
same condition under a single unified `#if BUILDFLAG(...)` or `#if defined(...)`
block within the same access section. Avoid scattering redundant preprocessor
directives, interleaving separate `#if` blocks for declarations with identical
conditions, or appending fields at the bottom.

**Why.** Consolidating shared preprocessor guards eliminates repetitive
`#if`/`#endif` boilerplate, prevents fragmentation of class interfaces across
build configurations, and keeps related platform APIs grouped. Grouping member
variables of like types improves readability and optimizes memory layout by
reducing padding between fields.

## Examples

Bad:

```cpp
class CPDF_ImageRenderer {
  bool StartDIBBase();
#if BUILDFLAG(IS_WIN)
  bool StartDIBBaseFallback();
#endif
  bool StartRenderDIBBase();
#if BUILDFLAG(IS_WIN)
  bool ContinueTransform(PauseIndicatorIface* pPause);
  bool IsPrinting() const;
#endif

  bool m_bLoadMask = false;
  CPDF_ColorSpace::Family m_GroupFamily = CPDF_ColorSpace::Family::kUnknown;
  bool m_bInGroup = false;
};
```

Good:

```cpp
class CPDF_ImageRenderer {
  bool StartDIBBase();
  bool StartRenderDIBBase();
#if BUILDFLAG(IS_WIN)
  bool StartDIBBaseFallback();
  bool ContinueTransform(PauseIndicatorIface* pPause);
  bool IsPrinting() const;
#endif

  bool m_bLoadMask = false;
  bool m_bInGroup = false;
  CPDF_ColorSpace::Family m_GroupFamily = CPDF_ColorSpace::Family::kUnknown;
};
```
