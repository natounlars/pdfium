---
name: pdfium/verify-baseline-state-before-mutating-pages-in-tests
description: When testing document or page mutations, verify baseline object counts and checksums before mutating, and use fixtures without pre-existing target objects to prevent vacuous assertions
rubric: testing
severity: should_fix
---

**Rule.** In unit and embedder tests that modify loaded documents or pages (such
as adding, removing, or transforming page objects, form fields, or annotations),
verify the initial baseline state—such as checking initial object counts or
rendering checksums—before applying mutations. Additionally, when testing that
newly added or modified objects are correctly created or saved, select a
baseline document that does not already contain objects of that type (or verify
exact count deltas and unique object properties) to prevent assertions from
passing vacuously.

**Why.** Asserting baseline conditions before modifying a loaded document
ensures that subsequent state assertions accurately reflect the mutation rather
than pre-existing fixture artifacts. If a baseline document already contains
objects of the type being added, simple existence checks will pass vacuously
even if the mutation or serialization failed.

## Examples

Bad:

```cpp
// Mutating without verifying baseline, or using a fixture that already
// contains the target object type (e.g., text objects in hello_world.pdf).
ASSERT_TRUE(OpenDocument("hello_world.pdf"));
ScopedEmbedderTestPage page = LoadScopedPage(0);
ScopedFPDFPageObject text_obj(
    FPDFPageObj_NewTextObj(document(), "Arial", 12.0f));
FPDFPage_InsertObject(page.get(), text_obj.release());
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

// Existence check passes vacuously due to pre-existing text objects.
EXPECT_TRUE(HasPageObjectOfType(saved_page.get(), FPDF_PAGEOBJ_TEXT));
```

Good:

```cpp
// Select a fixture without target object types (e.g., rectangles.pdf for text)
// and verify baseline state (counts, checksums) before mutating.
ASSERT_TRUE(OpenDocument("rectangles.pdf"));
ScopedEmbedderTestPage page = LoadScopedPage(0);
constexpr int kOriginalObjectCount = 8;
EXPECT_EQ(kOriginalObjectCount, FPDFPage_CountObjects(page.get()));

ScopedFPDFPageObject text_obj(
    FPDFPageObj_NewTextObj(document(), "Arial", 12.0f));
FPDFPage_InsertObject(page.get(), text_obj.release());
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));

// Verify exact count delta and newly added object presence.
EXPECT_EQ(kOriginalObjectCount + 1, FPDFPage_CountObjects(saved_page.get()));
EXPECT_TRUE(HasPageObjectOfType(saved_page.get(), FPDF_PAGEOBJ_TEXT));
```
