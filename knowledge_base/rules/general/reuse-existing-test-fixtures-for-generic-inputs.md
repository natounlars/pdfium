---
name: pdfium/reuse-existing-test-fixtures-for-generic-inputs
description: When writing unit or embedder tests requiring sample PDF documents, reuse existing fixtures in testing/resources instead of adding redundant PDF files
rubric: readability
severity: should_fix
---

**Rule.** When writing unit or embedder tests that need sample or multi-page PDF
documents, reuse existing standard test fixtures from testing/resources/ (such
as rectangles.pdf or rectangles_multi_pages.pdf) rather than introducing
redundant new PDF files. Reserve new custom PDF fixtures strictly for test cases
exercising specific document structures, corrupt syntax, or features not present
in existing shared assets.

**Why.** Adding duplicate or near-identical PDF fixtures increases repository
size, maintenance overhead, and test noise. Reusing established shared fixtures
keeps tests concise and makes feature-specific fixture requirements immediately
obvious.

## Examples

Bad:

```cpp
// Adding a redundant custom PDF file for generic multi-page inputs
ScopedFPDFDocument source_doc(FPDF_LoadDocument(
    PathService::GetTestFilePath("custom_multipage_sample.pdf").c_str(),
    nullptr));
ASSERT_TRUE(source_doc);
```

Good:

```cpp
// Reusing an existing shared test fixture from testing/resources/
ScopedFPDFDocument source_doc(FPDF_LoadDocument(
    PathService::GetTestFilePath("rectangles_multi_pages.pdf").c_str(),
    nullptr));
ASSERT_TRUE(source_doc);
```
