---
name: pdfium/core/skip-rotation-matrix-transformations-when-rotation-is-zero
description: When applying matrix transformations to compensate for page or object orientation, check that the rotation is non-zero before executing translation and rotation operations.
rubric: safety
severity: should_fix
---

**Rule.** When performing matrix transformations to compensate for page or
annotation rotation (such as handling kNoRotate flags), guard the transformation
with a check that rotation is non-zero (e.g., GetPageRotation() != 0). Avoid
executing translation and rotation matrix multiplications when the rotation
angle is zero.

**Why.** When rotation is zero, translation and rotation transformations resolve
to an identity operation. Skipping the transformation block avoids unnecessary
matrix multiplications and trigonometric angle calculations.

## Examples

Bad:

```cpp
if (pAnnot->GetFlags() & pdfium::annotation_flags::kNoRotate) {
  matrix->Concat({1, 0, 0, 1, -offset_x, -offset_y});
  const float angle = FXSYS_PI / 2 * pPage->GetPageRotation();
  matrix->Rotate(angle);
  matrix->Concat({1, 0, 0, 1, offset_x, offset_y});
}
```

Good:

```cpp
if ((pAnnot->GetFlags() & pdfium::annotation_flags::kNoRotate) &&
    pPage->GetPageRotation() != 0) {
  matrix->Concat({1, 0, 0, 1, -offset_x, -offset_y});
  const float angle = FXSYS_PI / 2 * pPage->GetPageRotation();
  matrix->Rotate(angle);
  matrix->Concat({1, 0, 0, 1, offset_x, offset_y});
}
```
