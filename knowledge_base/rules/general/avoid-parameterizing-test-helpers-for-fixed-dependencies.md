---
name: pdfium/avoid-parameterizing-test-helpers-for-fixed-dependencies
description: When defining test helper methods that operate on fixed test data, instantiate internal dependencies directly inside the helper instead of parameterizing them
rubric: design
severity: should_fix
---

**Rule.** Do not parameterize test helper functions or fixture methods with
arguments that are constant across callers or tightly coupled to hardcoded test
data inside the helper. Instantiate, load, or construct such dependencies
directly within the helper to keep test call sites concise and self-contained.

**Why.** Passing fixed or hardcoded test dependencies as helper parameters
introduces unnecessary configurability and forces every test caller to repeat
boilerplate setup code. Loading or constructing the dependency directly within
the helper simplifies call sites and encapsulates helper-internal preconditions.

## Examples

Bad:

```cpp
void InsertNewTextObject(const FPDF_PAGE& page, const FPDF_FONT& font) {
  FPDF_PAGEOBJECT text_obj =
      FPDFPageObj_CreateTextObj(document(), font, 24.0f);
  ScopedFPDFWideString text = GetFPDFWideString(L"Sample text");
  EXPECT_TRUE(FPDFText_SetText(text_obj, text.get()));
  FPDFPage_InsertObject(page, text_obj);
}

// At test call site:
ScopedFPDFFont font = LoadTestFont();
ASSERT_TRUE(font);
InsertNewTextObject(page.get(), font.get());
```

Good:

```cpp
void InsertNewTextObject(const FPDF_PAGE& page) {
  ScopedFPDFFont font = LoadTestFont();
  ASSERT_TRUE(font);
  FPDF_PAGEOBJECT text_obj =
      FPDFPageObj_CreateTextObj(document(), font.get(), 24.0f);
  ScopedFPDFWideString text = GetFPDFWideString(L"Sample text");
  EXPECT_TRUE(FPDFText_SetText(text_obj, text.get()));
  FPDFPage_InsertObject(page, text_obj);
}

// At test call site:
ASSERT_NO_FATAL_FAILURE(InsertNewTextObject(page.get()));
```
