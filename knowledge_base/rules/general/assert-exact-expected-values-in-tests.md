---
name: pdfium/assert-exact-expected-values-in-tests
description: When asserting deterministic test fixture states, calculations, or post-conditions, assert exact literal or constant values rather than loose inequalities or relative arithmetic
rubric: testing
severity: should_fix
---

**Rule.** In unit and embedder tests operating on deterministic data—including
fixed test fixtures, static asset files (e.g., loaded via GetFileContents),
element/character/object counts (such as FPDFPage_CountObjects,
FPDFText_CountChars, or FPDFFormObj_CountObjects), and deterministic
calculations—assert exact expected literal values or named constants using
EXPECT_EQ or ASSERT_EQ (e.g., ASSERT_EQ(0, count) or EXPECT_EQ(kExpectedCount,
count)). Avoid loose inequalities or non-zero/non-empty checks (such as
EXPECT_NE(0, ...), ASSERT_GT(..., 0), EXPECT_GE, or ASSERT_FALSE(data.empty()))
as well as relative arithmetic expressions on baseline variables (e.g.,
ASSERT_EQ(original_count - 1, count)). Additionally, access deterministic
fixture elements directly by index (e.g., FPDFPage_GetObject(..., 0)) instead of
searching in loops, and write inline comments describing the exact resulting
state (e.g., 'no objects left') rather than relative deltas.

**Why.** Asserting exact literal or constant values explicitly verifies that
test fixtures and assets have parsed and loaded completely without corruption or
truncation, and immediately catches arithmetic regressions or logic errors that
would otherwise pass relative calculations or loose inequality checks. It avoids
mental arithmetic indirection, eliminates unnecessary search loops in test
bodies, and prevents masked bugs where an unexpected baseline count allows
invalid subsequent states to pass.

## Examples

Bad:

```cpp
// Variant 1: Loose inequality or search loop on deterministic fixtures/assets
ASSERT_GT(font_data.size(), 0u);
ASSERT_GE(FPDFPage_CountObjects(page.get()), 1);
for (int i = 0; i < FPDFPage_CountObjects(page.get()); ++i) {
  FPDF_PAGEOBJECT obj = FPDFPage_GetObject(page.get(), i);
  if (FPDFPageObj_GetType(obj) == FPDF_PAGEOBJ_FORM) {
    form_obj = obj;
    break;
  }
}

// Variant 2: Loose checks on deterministic calculations
EXPECT_NE(0u, r);
EXPECT_GT(font.GetEmboldenLevelForLoad(), 0);

// Variant 3: Relative arithmetic on baseline count instead of exact literal
int form_obj_count = FPDFFormObj_CountObjects(form_obj);
ASSERT_TRUE(FPDFFormObj_RemoveObject(form_obj, page_obj));
// After removing the image, the form should have one fewer object.
ASSERT_EQ(form_obj_count - 1, FPDFFormObj_CountObjects(form_obj));
```

Good:

```cpp
// Variant 1: Exact size/count and direct indexing without search loops
ASSERT_EQ(16427228u, font_data.size());
ASSERT_EQ(1, FPDFPage_CountObjects(page.get()));
FPDF_PAGEOBJECT form_obj = FPDFPage_GetObject(page.get(), 0);
ASSERT_TRUE(form_obj);
ASSERT_EQ(FPDF_PAGEOBJ_FORM, FPDFPageObj_GetType(form_obj));

// Variant 2: Assert exact values for deterministic calculations
EXPECT_EQ(180u, r);
EXPECT_EQ(font.GetEmboldenLevelForLoad(), 70);

// Variant 3: Direct literal and comment describing exact post-condition state
int form_obj_count = FPDFFormObj_CountObjects(form_obj);
ASSERT_TRUE(FPDFFormObj_RemoveObject(form_obj, page_obj));
// After removing the image, the form should have no objects left.
ASSERT_EQ(0, FPDFFormObj_CountObjects(form_obj));
```
