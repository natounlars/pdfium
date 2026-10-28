---
name: pdfium/avoid-dummy-page-setup-for-standalone-page-objects
description: When writing embedder tests that only inspect or mutate standalone page objects in memory, omit dummy page creation, FPDFPage_InsertObject(), and FPDFPage_GenerateContent()
rubric: readability
severity: should_fix
---

**Rule.** In embedder tests that only construct and inspect or mutate standalone
page objects in memory, do not create dummy documents or pages, insert objects
with FPDFPage_InsertObject(), or invoke FPDFPage_GenerateContent(). Manage
standalone page object lifecycles directly (using ScopedFPDFPageObject) without
adding unused page generation boilerplate.

**Why.** Standalone page object APIs operate directly on in-memory object
structures. Creating dummy pages, inserting objects, and generating content
streams adds unnecessary boilerplate and execution overhead when page
serialization and rendering are not under test.

## Examples

Bad:

```cpp
CreateEmptyDocument();
ScopedFPDFPage page(FPDFPage_New(document(), 0, 612, 792));
ScopedFPDFPageObject path(FPDFPageObj_CreateNewPath(100, 100));
EXPECT_TRUE(FPDFPath_SetDrawMode(path.get(), FPDF_FILLMODE_ALTERNATE, 1));
EXPECT_TRUE(FPDFPage_InsertObject(page.get(), path.release()));
EXPECT_TRUE(FPDFPage_GenerateContent(page.get()));
```

Good:

```cpp
ScopedFPDFPageObject path(FPDFPageObj_CreateNewPath(100, 100));
EXPECT_TRUE(FPDFPath_SetDrawMode(path.get(), FPDF_FILLMODE_ALTERNATE, 1));
int fill_mode = 0;
FPDF_BOOL stroke = 0;
EXPECT_TRUE(FPDFPath_GetDrawMode(path.get(), &fill_mode, &stroke));
EXPECT_EQ(FPDF_FILLMODE_ALTERNATE, fill_mode);
EXPECT_TRUE(stroke);
```
