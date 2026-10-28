---
name: pdfium/extract-repeated-test-inspection-loops-into-helpers
description: When tests repeat inspection or verification loops across multiple assertion phases, extract the traversal logic into a helper lambda or function
rubric: design
severity: nit
---

**Rule.** In unit and embedder tests, extract repeated verification, traversal,
or inspection loops (such as counting or finding specific page objects,
annotations, or nodes before and after mutations) into a local helper lambda or
helper function. Do not duplicate manual iteration and search loops across
multiple assertion steps within a test.

**Why.** Duplicating manual iteration loops across different assertion phases of
a test clutters the test body, obscures intent, and increases the risk of subtle
assertion copy-paste bugs. Encapsulating traversal logic in a local helper
lambda eliminates duplicate code and makes baseline and mutated state assertions
clear and concise.

## Examples

Bad:

```cpp
// Verify original document has no text objects.
const int original_count = FPDFPage_CountObjects(page.get());
for (int i = 0; i < original_count; ++i) {
  FPDF_PAGEOBJECT obj = FPDFPage_GetObject(page.get(), i);
  ASSERT_NE(FPDF_PAGEOBJ_TEXT, FPDFPageObj_GetType(obj));
}

// Mutate page and re-verify text object presence with another loop.
int saved_count = FPDFPage_CountObjects(saved_page.get());
bool found_text = false;
for (int i = 0; i < saved_count; ++i) {
  FPDF_PAGEOBJECT obj = FPDFPage_GetObject(saved_page.get(), i);
  if (FPDFPageObj_GetType(obj) == FPDF_PAGEOBJ_TEXT) {
    found_text = true;
    break;
  }
}
EXPECT_TRUE(found_text);
```

Good:

```cpp
auto count_text_objects = [](FPDF_PAGE page) {
  int count = 0;
  for (int i = 0; i < FPDFPage_CountObjects(page); ++i) {
    FPDF_PAGEOBJECT obj = FPDFPage_GetObject(page, i);
    if (FPDFPageObj_GetType(obj) == FPDF_PAGEOBJ_TEXT) {
      ++count;
    }
  }
  return count;
};

EXPECT_EQ(0, count_text_objects(page.get()));
// Mutate page...
EXPECT_EQ(1, count_text_objects(saved_page.get()));
```
