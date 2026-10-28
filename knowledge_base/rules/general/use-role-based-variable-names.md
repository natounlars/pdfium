---
name: pdfium/use-role-based-variable-names
description: When declaring variables for interacting objects or resources, use descriptive, role-indicating names (like source_doc or dest_doc) rather than generic lettered or numbered placeholders with explanatory comments
rubric: readability
severity: nit
---

**Rule.** When declaring variables representing interacting objects,
inputs/outputs, or distinct roles in a function or test (such as import/export
sources and destinations), use descriptive, role-indicating names (e.g.
`source_doc` and `dest_doc`) rather than generic numbered or lettered
placeholders (e.g. `doc_a`, `doc_b`) accompanied by explanatory comments.

**Why.** Descriptive variable names communicate intent directly at every call
site and usage point across the function, preventing confusion between inputs
and outputs and eliminating the need for clarifying comments.

## Examples

Bad:

```cpp
// Load doc_a manually (source) to get pages to move
FPDF_DOCUMENT doc_a = FPDF_LoadDocument(
    PathService::GetTestFilePath("multipage.pdf").c_str(), nullptr);
ASSERT_TRUE(FPDF_ImportPages(doc_b, doc_a, "1, 4, 2", 4));
```

Good:

```cpp
ScopedFPDFDocument source_doc(FPDF_LoadDocument(
    PathService::GetTestFilePath("multipage.pdf").c_str(), nullptr));
ASSERT_TRUE(FPDF_ImportPages(dest_doc, source_doc.get(), "1, 4, 2", 4));
```
