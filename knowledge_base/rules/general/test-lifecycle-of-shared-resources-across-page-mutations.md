---
name: pdfium/test-lifecycle-of-shared-resources-across-page-mutations
description: When testing operations that modify or flatten pages sharing document resources, test intermediate retention while references remain and final cleanup after modifying all referencing pages
rubric: testing
severity: should_fix
---

**Rule.** When testing document modification operations that manage shared
resources across pages (such as page flattening, annotation removal, form field
deletion, or object cleanup), test the full multi-page lifecycle. Assert the
intermediate state where shared resources are preserved while references remain
on other pages, and assert the final state where shared resources are purged
once all referencing pages have been modified.

**Why.** Testing only partial or single-page modifications verifies that shared
resources are retained while still referenced, but fails to test that cleanup
logic properly deletes or prunes shared structures (such as AcroForm
dictionaries or shared annotation arrays) once all referencing pages are
modified or removed.

## Examples

Bad:

```cpp
TEST_F(FPDFFlattenEmbedderTest, FlattenSharedAnnotArrayKeepsAcroForm) {
  ASSERT_TRUE(OpenDocument("bug_shared_annots.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  EXPECT_EQ(FPDFPage_Flatten(page.get(), FLAT_NORMALDISPLAY), FLATTEN_SUCCESS);

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  EXPECT_EQ(FORMTYPE_ACRO_FORM, FPDF_GetFormType(saved_doc.get()));
}
```

Good:

```cpp
TEST_F(FPDFFlattenEmbedderTest, FlattenSharedAnnotArrayKeepsAcroForm) {
  ASSERT_TRUE(OpenDocument("bug_shared_annots.pdf"));
  ScopedPage page = LoadScopedPage(0);
  ASSERT_TRUE(page);
  EXPECT_EQ(FPDFPage_Flatten(page.get(), FLAT_NORMALDISPLAY), FLATTEN_SUCCESS);

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  {
    ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
    ASSERT_TRUE(saved_doc);
    EXPECT_EQ(FORMTYPE_ACRO_FORM, FPDF_GetFormType(saved_doc.get()));
  }
  ClearString();

  ScopedPage page1 = LoadScopedPage(1);
  ASSERT_TRUE(page1);
  EXPECT_EQ(FPDFPage_Flatten(page1.get(), FLAT_NORMALDISPLAY), FLATTEN_SUCCESS);

  EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
  ScopedSavedDoc saved_doc = OpenScopedSavedDocument();
  ASSERT_TRUE(saved_doc);
  EXPECT_EQ(FORMTYPE_NONE, FPDF_GetFormType(saved_doc.get()));
}
```
