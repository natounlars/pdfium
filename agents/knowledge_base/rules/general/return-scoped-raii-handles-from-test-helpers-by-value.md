---
name: pdfium/return-scoped-raii-handles-from-test-helpers-by-value
description: When writing test fixture setup helpers that initialize resources, encapsulate loading (such as LoadScopedPage) and return RAII handles by value marked [[nodiscard]]
rubric: design
severity: should_fix
---

**Rule.** In test fixtures (`EmbedderTest`) and setup helpers that acquire pages
or initialize document/form environments, encapsulate resource acquisition (such
as calling `LoadScopedPage()`) inside the helper and return move-enabled RAII
handle types (such as `EmbedderTest::ScopedPage`, `ScopedFPDFPage`, or
`ScopedFPDFBitmap`) by value, marked `[[nodiscard]]`. Avoid splitting test setup
across `void` helpers and separate resource-loading calls in each test body, and
do not pass raw `FPDF_PAGE` handles into fixture setup helpers.

**Why.** Move-capable RAII types transfer ownership to callers when returned by
value. Encapsulating resource acquisition (like `LoadScopedPage()`) inside
fixture setup helpers eliminates repetitive multi-line boilerplate across
`TEST_F` test cases while ensuring resource lifetimes and cleanup remain safely
scoped to the caller. Marking setup functions `[[nodiscard]]` prevents
accidental leaks or ignored setup states.

## Examples

Bad:

```cpp
// Bad: Helper is void, requiring separate page loading in every test case.
void CreateAndInitializeFormPDF() {
  m_pFormFillEnv = ...;
}

TEST_F(CPWLEditEmbedderTest, TypeText) {
  ScopedPage page = LoadScopedPage(0);
  CreateAndInitializeFormPDF();
  // ... test logic ...
}

// Bad: Helper requires callers to pass raw handles loaded beforehand.
void SetUpBAAnnot(FPDF_PAGE page) {
  form_fill_env_ =
      CPDFSDKFormFillEnvironmentFromFPDFFormHandle(form_handle());
  page_view_ =
      form_fill_env_->GetOrCreatePageView(IPDFPageFromFPDFPage(page));
}
```

Good:

```cpp
// Good: Encapsulates LoadScopedPage() and returns ScopedPage by value marked [[nodiscard]].
[[nodiscard]] ScopedPage CreateAndInitializeFormPDF() {
  ScopedPage page = LoadScopedPage(0);
  m_pFormFillEnv = ...;
  return page;
}

[[nodiscard]] ScopedPage SetUpBAAnnot() {
  ScopedPage page = LoadScopedPage(0);
  if (!page) {
    return ScopedPage();
  }
  form_fill_env_ =
      CPDFSDKFormFillEnvironmentFromFPDFFormHandle(form_handle());
  if (!form_fill_env_) {
    return ScopedPage();
  }
  page_view_ =
      form_fill_env_->GetOrCreatePageView(IPDFPageFromFPDFPage(page.get()));
  return page;
}

TEST_F(CPWLEditEmbedderTest, TypeText) {
  ScopedPage page = CreateAndInitializeFormPDF();
  ASSERT_TRUE(page);
  // ... test logic ...
}
```
