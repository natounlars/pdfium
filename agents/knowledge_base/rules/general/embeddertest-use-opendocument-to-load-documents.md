---
name: pdfium/embeddertest-use-opendocument-to-load-documents
description: In EmbedderTest test cases, load documents using OpenDocument() and use document() directly instead of calling FPDF_LoadDocument or declaring local alias variables
rubric: readability
severity: nit
---

**Rule.** In test cases inheriting from `EmbedderTest`, load test documents
using `OpenDocument()` or its variants (such as `OpenDocumentWithPassword()` or
`OpenDocumentLinearized()`) rather than manually resolving file paths with
`PathService::GetTestFilePath()` and calling `FPDF_LoadDocument()`. In
single-document test cases, access the loaded document directly via `document()`
instead of storing it in a redundant local alias variable (such as `doc` or
`target_doc`).

**Why.** `EmbedderTest::OpenDocument()` automatically resolves test file paths,
initializes form-fill, JavaScript, and XFA environments, and handles document
lifecycle and cleanup without boilerplate. In single-document tests, using
`document()` directly avoids redundant local alias variables and keeps test
assertions concise.

## Examples

Bad:

```cpp
// Manual path resolution and document loading:
std::string path = PathService::GetTestFilePath("document.pdf");
FPDF_DOCUMENT doc = FPDF_LoadDocument(path.c_str(), nullptr);
ASSERT_TRUE(doc);
// ...
FPDF_CloseDocument(doc);

// Redundant local alias variable for a single loaded document:
ASSERT_TRUE(OpenDocument("rectangles_multi_page_xfa.pdf"));
FPDF_DOCUMENT target_doc = document();
ASSERT_TRUE(target_doc);
EXPECT_EQ(FPDF_GetPageCount(target_doc), 5);
```

Good:

```cpp
// Load via fixture helper and access document() directly:
ASSERT_TRUE(OpenDocument("rectangles_multi_page_xfa.pdf"));
ASSERT_TRUE(document());
EXPECT_EQ(FPDF_GetPageCount(document()), 5);
```
