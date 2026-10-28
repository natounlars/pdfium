---
name: pdfium/prefer-direct-geometry-comparison
description: When comparing or operating on geometry objects and coordinates, use overloaded operators or shared CompareFS_* test helpers instead of individual member fields
rubric: readability
severity: should_fix
---

**Rule.** When performing arithmetic or comparisons on geometry objects (such as
`CFX_PointF`, `CFX_Point`, `CFX_SizeF`, `CFX_Size`, `CFX_FloatRect`, or
`CFX_RectF`), use their overloaded operators (`+`, `-`, `+=`, `-=`, `==`, `!=`)
directly. In test code asserting against coordinates, rectangles, or
transformation matrices (such as `FS_RECTF`, `FS_MATRIX`, `FS_POINTF`, or
`RectDouble` / `FS_RECT_DOUBLE`), reuse shared comparison helpers from
`testing/utils/compare_coordinates.h` (such as `CompareFS_RECTF()`,
`CompareFS_MATRIX()`, `CompareFS_RECT_DOUBLE()`, and their `_Three_Places`
variants, using `FSRectFFromCFXFloatRect()` when converting from
`CFX_FloatRect`) rather than writing field-by-field assertions
(`EXPECT_FLOAT_EQ`, `EXPECT_DOUBLE_EQ`) or defining duplicate local verification
functions.

**Why.** Geometry classes provide overloaded arithmetic and equality operators,
and the test framework provides centralized coordinate comparison helpers with
consistent floating-point tolerances. Using whole-object operators and shared
comparison helpers eliminates verbose field-by-field boilerplate, avoids code
duplication across test suites, and prevents subtle bugs from omitted fields or
inconsistent tolerance checks.

## Examples

Bad:

```cpp
// In production code:
if (rect1.left == rect2.left && rect1.bottom == rect2.bottom &&
    rect1.right == rect2.right && rect1.top == rect2.top) {
  return;
}
ptNew = CFX_PointF(word.location().x + ptOffset.x,
                   word.location().y + ptOffset.y);

// In test code (field-by-field or custom local verification functions):
EXPECT_FLOAT_EQ(larger_rect.left, updated_rect.left);
EXPECT_FLOAT_EQ(larger_rect.top, updated_rect.top);
EXPECT_FLOAT_EQ(larger_rect.right, updated_rect.right);
EXPECT_FLOAT_EQ(larger_rect.bottom, updated_rect.bottom);

void VerifyRectExact(const RectEdges& expected, const FS_RECTF& actual) {
  EXPECT_FLOAT_EQ(expected.left, actual.left);
  EXPECT_FLOAT_EQ(expected.top, actual.top);
  EXPECT_FLOAT_EQ(expected.right, actual.right);
  EXPECT_FLOAT_EQ(expected.bottom, actual.bottom);
}
```

Good:

```cpp
// In production code:
if (rect1 == rect2) {
  return;
}
ptNew = word.location() + ptOffset;

// In test code (reusing shared comparison helpers):
#include "testing/utils/compare_coordinates.h"

CompareFS_RECTF(kLargerRect, updated_rect);
CompareFS_RECTF({4.0f, 1.0f, 3.0f, 2.0f}, rect);
CompareFS_RECTF(kRect, FSRectFFromCFXFloatRect(stream_dict->GetRectFor("BBox")));
CompareFS_MATRIX(kExpectedMatrix, matrix);
```
