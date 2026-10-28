---
name: pdfium/assert-state-of-initial-objects-in-multi-object-tests
description: When testing shared state, isolation, or state leakage across multiple objects, assert expected properties on initial objects rather than only subsequent ones
rubric: testing
severity: should_fix
---

**Rule.** When writing tests that verify isolation, shared state, or state
leakage across multiple objects or access paths, explicitly assert the expected
state and properties of initial objects as well as subsequent objects. Do not
merely access or instantiate the first object to induce side effects without
verifying its baseline state before and after subsequent operations.

**Why.** Testing only subsequent objects leaves initial objects unverified and
fails to prove whether all objects independently maintain their expected state
or if initial state was corrupted. Asserting state on initial as well as
subsequent objects ensures complete test coverage of multi-object interactions.

## Examples

Bad:

```cpp
ScopedFPDFAnnotation annotation1(FPDFPage_GetAnnot(page.get(), 0));
ASSERT_TRUE(FPDFAnnot_GetObject(annotation1.get(), 0));

// Only verifies matrix on the second annotation object, leaving
// annotation1's state unverified.
ScopedFPDFAnnotation annotation2(FPDFPage_GetAnnot(page.get(), 1));
FPDF_PAGEOBJECT page_object2 = FPDFAnnot_GetObject(annotation2.get(), 0);
ASSERT_TRUE(page_object2);
FS_MATRIX matrix2;
ASSERT_TRUE(FPDFPageObj_GetMatrix(page_object2, &matrix2));
EXPECT_FLOAT_EQ(2.0f, matrix2.a);
```

Good:

```cpp
ScopedFPDFAnnotation annotation1(FPDFPage_GetAnnot(page.get(), 0));
FPDF_PAGEOBJECT page_object1 = FPDFAnnot_GetObject(annotation1.get(), 0);
ASSERT_TRUE(page_object1);
FS_MATRIX matrix1;
ASSERT_TRUE(FPDFPageObj_GetMatrix(page_object1, &matrix1));
EXPECT_FLOAT_EQ(1.0f, matrix1.a);
EXPECT_FLOAT_EQ(0.0f, matrix1.b);

ScopedFPDFAnnotation annotation2(FPDFPage_GetAnnot(page.get(), 1));
FPDF_PAGEOBJECT page_object2 = FPDFAnnot_GetObject(annotation2.get(), 0);
ASSERT_TRUE(page_object2);
FS_MATRIX matrix2;
ASSERT_TRUE(FPDFPageObj_GetMatrix(page_object2, &matrix2));
EXPECT_FLOAT_EQ(2.0f, matrix2.a);
EXPECT_FLOAT_EQ(0.0f, matrix2.b);
```
