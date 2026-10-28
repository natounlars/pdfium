---
name: pdfium/avoid-redundant-default-enum-sentinels
description: When defining backend or configuration selection enums where a concrete implementation is the default, assign it directly as value 0 instead of adding a redundant *_DEFAULT sentinel.
rubric: design
severity: should_fix
---

**Rule.** When defining configuration, backend, or engine selection enums where
a specific concrete implementation serves as the default baseline, assign that
concrete option directly as the first entry (value 0). Avoid introducing
separate `*_DEFAULT` sentinel entries or aliases.

**Why.** A separate default sentinel creates ambiguity over whether callers
should pass the sentinel or the concrete implementation, requires redundant
handling in switches, and duplicates enum values.

## Examples

Bad:

```cpp
typedef enum {
  FPDF_RENDERERTYPE_DEFAULT = 0,  // AGG backend default.
  FPDF_RENDERERTYPE_AGG = 1,
#if defined(_SKIA_SUPPORT_)
  FPDF_RENDERERTYPE_SKIA = 2,
#endif
} FPDF_RENDERER_TYPE;
```

Good:

```cpp
typedef enum {
  FPDF_RENDERERTYPE_AGG = 0,
#if defined(_SKIA_SUPPORT_)
  FPDF_RENDERERTYPE_SKIA = 1,
#endif
} FPDF_RENDERER_TYPE;
```
