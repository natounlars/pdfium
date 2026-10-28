---
name: pdfium/use-assert-over-expect-before-pointer-dereference
description: In tests, use fatal ASSERT_* (or ADD_FAILURE in non-void helpers) for setup, loaders, and pointer/handle validity before use, reserving non-fatal EXPECT_* for independent verifications
rubric: safety
severity: should_fix
---

**Rule.** In GoogleTest test suites (unit tests, embedder tests, and test
fixtures), use fatal `ASSERT_*` macros (such as `ASSERT_TRUE`, `ASSERT_NE`,
`ASSERT_GE`) rather than `EXPECT_*` or unchecked operations for prerequisite
setup, resource allocations, fallible loaders, and preconditions whose failure
would cause undefined behavior or crashes:
- **Pointers, Handles, and Optionals**: Verify nullable raw pointers, smart pointers (`RetainPtr`, `std::unique_ptr`), scoped handles (`ScopedFPDF*`, `ScopedPage`, `ScopedEmbedderTestPage`), and `std::optional` validity (e.g., `ASSERT_TRUE(ptr)`, `ASSERT_TRUE(opt.has_value())`) immediately after retrieval or casting before dereferencing members or calling methods (such as `GetFontDict()`, `GetArrayFor()`, `GetDictFor()`).
- **Fallible Loaders and Object Factories**: Assert critical setup steps, buffer allocations, document/page loading, or object creation functions (such as `OpenDocument()`, `LoadScopedPage()`, `LoadPage()`, `LoadSavedPage()`, `FPDFBitmap_CreateEx()`, `FPDFPageObj_NewImageObj()`, `FPDF_SaveAsCopy()`) before proceeding to rendering, comparison helpers, or form initializers. Do not add redundant `ASSERT_TRUE(document())` checks immediately after `ASSERT_TRUE(OpenDocument(...))`, as `OpenDocument()` already guarantees document validity on return.
- **Container Bounds**: Assert container sizes or bounds (e.g., `ASSERT_GE(container.size(), N)`) before indexed access.
- **Non-void Helper Methods**: In non-void helper functions where fatal `ASSERT_*` macros cannot be used (because they return void), record failure with `ADD_FAILURE()` and return an invalid/empty object early.
- **Independent Verifications**: Conversely, prefer non-fatal `EXPECT_*` checks (such as `EXPECT_EQ`, `EXPECT_TRUE`, `EXPECT_THAT`) for independent property and value verifications so test execution continues and reports all failing conditions in a single run.

**Why.** Dereferencing a null pointer, empty handle, or unpopulated
`std::optional` causes an unhandled segfault or process abort that terminates
the test runner without clear failure diagnostics. Using fatal `ASSERT_*` macros
halts the failing test cleanly immediately upon precondition failure, preventing
undefined behavior and misleading cascading crashes. In non-void helper
functions where `ASSERT_*` cannot return a value, `ADD_FAILURE()` ensures
failures are properly reported while returning cleanly. Conversely,
`OpenDocument()` already verifies document validity upon returning true, making
immediate `ASSERT_TRUE(document())` checks redundant. Finally, using `EXPECT_*`
for independent value verifications ensures all failing assertions in a test run
are reported simultaneously rather than stopping at the first mismatch.

## Examples

Bad:

```cpp
// Bad: Unchecked dereference or non-fatal EXPECT_* crashes on null / empty optional
RetainPtr<const CPDF_Dictionary> font_dict = typed_font->GetFontDict();
EXPECT_TRUE(font_dict);
RetainPtr<const CPDF_Array> descendant_array =
    font_dict->GetArrayFor("DescendantFonts");

auto* combo_box = static_cast<CFFL_ComboBox*>(GetCFFLFormField());
EXPECT_EQ(L"Banana", combo_box->GetSelectExportText());  // Crashes if null

std::optional<FX_RECT> rect = path.GetBoundingBox();
EXPECT_TRUE(rect.has_value());
EXPECT_EQ(10, rect->left);  // Continues into crash if nullopt

// Bad: Redundant document() check after OpenDocument(); unchecked object factory
ASSERT_TRUE(OpenDocument("rectangles.pdf"));
ASSERT_TRUE(document());
ScopedEmbedderTestPage page = LoadScopedPage(0);
FPDF_PAGEOBJECT img = FPDFPageObj_NewImageObj(document());
EXPECT_FALSE(FPDFPage_InsertObjectAtIndex(page.get(), img, 4));

// Bad: Unchecked loader in non-void helper method
ScopedPage SetUpPage() {
  ScopedPage page = LoadScopedPage(0);
  m_pFormFillEnv = CPDFSDKFormFillEnvironmentFromFPDFFormHandle(form_handle());
  return page;
}

// Bad: Using EXPECT_* on prerequisite setup; ASSERT_* on independent checks
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
ScopedFPDFBitmap bitmap(FPDFBitmap_CreateEx(w, h, format, nullptr, stride));
EXPECT_TRUE(bitmap);
ASSERT_EQ(widths->GetIntegerAt(0), 1);
ASSERT_EQ(widths->GetIntegerAt(2), 17);
```

Good:

```cpp
// Good: Fatal ASSERT_* halts test immediately before pointer / optional dereference
RetainPtr<const CPDF_Dictionary> font_dict = typed_font->GetFontDict();
ASSERT_TRUE(font_dict);
RetainPtr<const CPDF_Array> descendant_array =
    font_dict->GetArrayFor("DescendantFonts");

auto* combo_box = static_cast<CFFL_ComboBox*>(GetCFFLFormField());
ASSERT_TRUE(combo_box);
EXPECT_EQ(L"Banana", combo_box->GetSelectExportText());

std::optional<FX_RECT> rect = path.GetBoundingBox();
ASSERT_TRUE(rect.has_value());
EXPECT_EQ(10, rect->left);

// Good: Asserts OpenDocument(), page, and object validity without redundant document() check
ASSERT_TRUE(OpenDocument("rectangles.pdf"));
ScopedEmbedderTestPage page = LoadScopedPage(0);
ASSERT_TRUE(page);
FPDF_PAGEOBJECT img = FPDFPageObj_NewImageObj(document());
ASSERT_TRUE(img);
EXPECT_FALSE(FPDFPage_InsertObjectAtIndex(page.get(), img, 4));

// Good: Uses ADD_FAILURE() and returns early in non-void helper methods
ScopedPage SetUpPage() {
  ScopedPage page = LoadScopedPage(0);
  if (!page) {
    ADD_FAILURE();
    return ScopedPage();
  }
  m_pFormFillEnv = CPDFSDKFormFillEnvironmentFromFPDFFormHandle(form_handle());
  return page;
}

// Good: Fatal ASSERT_* for setup; non-fatal EXPECT_* for independent value checks
ASSERT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
ScopedFPDFBitmap bitmap(FPDFBitmap_CreateEx(w, h, format, nullptr, stride));
ASSERT_TRUE(bitmap);
ASSERT_GE(widths->size(), 3u);
EXPECT_EQ(widths->GetIntegerAt(0), 1);
EXPECT_EQ(widths->GetIntegerAt(2), 17);
```
