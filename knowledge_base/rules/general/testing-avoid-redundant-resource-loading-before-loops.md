---
name: pdfium/testing-avoid-redundant-resource-loading-before-loops
description: When writing tests that iterate over document pages or resources in loops, avoid redundant pre-loading or initialization calls before the loop
rubric: readability
severity: nit
---

**Rule.** In tests, avoid redundant resource loading or initialization (such as
`LoadPage(...)` or `LoadScopedPage(...)`) prior to loops or helper functions
that immediately load, iterate over, and assert those same resources. Perform
the loading and validity checks solely inside the loop or helper.

**Why.** Pre-loading pages or resources before loops that immediately re-load
and validate them introduces redundant API calls, duplicate assertions, and dead
setup code.

## Examples

Bad:

```cpp
ASSERT_TRUE(OpenDocument("tagged_mcr_multipage.pdf"));
FPDF_PAGE page2 = LoadPage(1);
ASSERT_TRUE(page2);

for (int page_i : {0, 1}) {
  FPDF_PAGE page = LoadPage(page_i);
  ASSERT_TRUE(page);
  // ...
}
```

Good:

```cpp
ASSERT_TRUE(OpenDocument("tagged_mcr_multipage.pdf"));

for (int page_i : {0, 1}) {
  ScopedPage page = LoadScopedPage(page_i);
  ASSERT_TRUE(page);
  // ...
}
```
