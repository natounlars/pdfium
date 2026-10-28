---
name: pdfium/fpdfsdk/define-bidirectional-fpdf-handle-conversions
description: When defining conversion helpers between public FPDF_* opaque handle types and internal C++ types in fpdfsdk/cpdfsdk_helpers.h, define matching bidirectional pairs for both conversion directions
rubric: readability
severity: should_fix
---

**Rule.** When defining conversion helpers between public FPDF_* opaque handle
types and internal C++ types in fpdfsdk/cpdfsdk_helpers.h, always define
matching bidirectional helper functions for both conversion directions
(FPDF<Type>From<InternalType> and <InternalType>FromFPDF<Type>). Do not provide
only a unidirectional unwrapping or wrapping helper.

**Why.** In fpdfsdk, opaque public FPDF_* types and internal C++ implementation
types are bridged using inline helper functions rather than direct
reinterpret_cast calls across the codebase. Defining conversion helpers in
bidirectional pairs provides consistent, uniform conversions across the public
API boundary and prevents future call sites from falling back to raw casts.

## Examples

Bad:

```cpp
// Only defines the unwrapping direction
#if defined(PDF_USE_SKIA)
inline SkCanvas* SkCanvasFromFPDFSkiaCanvas(FPDF_SKIA_CANVAS canvas) {
  return reinterpret_cast<SkCanvas*>(canvas);
}
#endif
```

Good:

```cpp
// Defines matched bidirectional conversion helpers
#if defined(PDF_USE_SKIA)
inline FPDF_SKIA_CANVAS FPDFSkiaCanvasFromSkCanvas(SkCanvas* canvas) {
  return reinterpret_cast<FPDF_SKIA_CANVAS>(canvas);
}

inline SkCanvas* SkCanvasFromFPDFSkiaCanvas(FPDF_SKIA_CANVAS canvas) {
  return reinterpret_cast<SkCanvas*>(canvas);
}
#endif
```
