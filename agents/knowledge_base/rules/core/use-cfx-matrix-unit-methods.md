---
name: pdfium/core/use-cfx-matrix-unit-methods
description: When computing transformed X or Y unit vector lengths from a CFX_Matrix, use GetXUnit() and GetYUnit() instead of manual norm calculations
rubric: readability
severity: should_fix
---

**Rule.** Use CFX_Matrix::GetXUnit() and CFX_Matrix::GetYUnit() to determine
transformed unit vector lengths or scaling factors along the X and Y axes,
rather than manually computing Euclidean norms via FXSYS_sqrt2(), hypot(),
hypotf(), or sqrt() on matrix components (a, b, c, d).

**Why.** CFX_Matrix::GetXUnit() and GetYUnit() encapsulate unit vector length
calculations and provide optimized fast paths when matrix rotation or skew
components are zero, avoiding duplicated math calculations and improving
readability across renderers and geometry transformations.

## Examples

Bad:

```cpp
int dest_width =
    pdfium::base::checked_cast<int>(ceil(FXSYS_sqrt2(matrix.a, matrix.b)));
int dest_height =
    pdfium::base::checked_cast<int>(ceil(FXSYS_sqrt2(matrix.c, matrix.d)));
```

Good:

```cpp
int dest_width =
    pdfium::base::checked_cast<int>(ceilf(matrix.GetXUnit()));
int dest_height =
    pdfium::base::checked_cast<int>(ceilf(matrix.GetYUnit()));
```
