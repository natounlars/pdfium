---
name: pdfium/reuse-input-constants-in-test-assertions
description: When asserting that a getter returns a value configured via a setter or input constant, reuse the constant directly instead of creating duplicate expected variables
rubric: readability
severity: nit
---

**Rule.** When verifying that a getter, accessor, or query returns an object
property configured via a setter or known input constant, assert directly
against the existing constant. Do not define duplicate literal values or
separate expected variables that replicate the input constant's contents.

**Why.** Reusing the configured constant eliminates code duplication, removes
redundant temporary variables, and prevents assertions from falling out of sync
when the test input constant is updated.

## Examples

Bad:

```cpp
static constexpr FS_MATRIX kMatrix = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
EXPECT_TRUE(FPDFPageObj_SetMatrix(rect, &kMatrix));

FS_MATRIX matrix;
EXPECT_TRUE(FPDFPageObj_GetMatrix(rect, &matrix));
FS_MATRIX expected_matrix = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
CompareFS_MATRIX(expected_matrix, matrix);
```

Good:

```cpp
static constexpr FS_MATRIX kMatrix = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
EXPECT_TRUE(FPDFPageObj_SetMatrix(rect, &kMatrix));

FS_MATRIX matrix;
EXPECT_TRUE(FPDFPageObj_GetMatrix(rect, &matrix));
CompareFS_MATRIX(kMatrix, matrix);
```
