---
name: pdfium/public/document-general-behavior-in-public-headers
description: In public API header comments (`public/*.h`), document general contracts, accurate cardinality, and caller preconditions directly rather than internal mechanics or specific use cases
rubric: readability
severity: nit
---

**Rule.** In public API header comments (`public/*.h`), document caller
expectations, preconditions, and general function semantics directly without
exposing internal implementation details or memory mechanics (such as string
interning or internal memory management). Describe the general contract rather
than framing the description around a specific internal use case or caller
motivation (qualifying illustrative scenarios with 'For instance, ...'). When an
operation, mark, or property applies across arbitrarily many consecutive or
related objects, accurately describe the cardinality (using 'all of them' or
'multiple') rather than implying pairwise limits with 'both'.

**Why.** Public C API headers define PDFium's external contract for library
embedders across different platforms. Exposing internal mechanics clutters the
public contract with details embedders cannot inspect or rely on, while focusing
on a specific internal use case or implying pairwise cardinality ('both')
obscures the API's general semantics and constraints.

## Examples

Bad:

```cpp
// Note: the |mark| param names use interned strings, so the memory for the
// params is owned by the document passed to the set param functions. So that
// original document must stay alive to add the |mark| to |page_object|.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_AddExistingMark(FPDF_PAGEOBJECT page_object,
                            FPDF_PAGEOBJECTMARK mark);

// When |active| is false, this makes the |page_object| be treated as if it
// wasn't in the document. While it is still present in the document, it will
// be excluded when generating contents of the page for saving, so that
// inactive page objects do not leak into copies.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_SetIsActive(FPDF_PAGEOBJECT page_object, FPDF_BOOL active);

// Add an existing content mark to a |page_object|. Adding the same |mark| to
// consecutive page objects results in generating a single mark that spans both
// objects in the PDF.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_AddMark(FPDF_PAGEOBJECT page_object, FPDF_PAGEOBJECTMARK mark);
```

Good:

```cpp
// The |page_object| and |mark| params must be associated with the
// same document.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_AddExistingMark(FPDF_PAGEOBJECT page_object,
                            FPDF_PAGEOBJECTMARK mark);

// When |active| is false, this makes the |page_object| be treated as if it
// wasn't in the document even though it is still held internally.
// (For instance, inactive objects are excluded when generating page contents).
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_SetIsActive(FPDF_PAGEOBJECT page_object, FPDF_BOOL active);

// Add an existing content mark to a |page_object|. If consecutive page objects
// have the same |mark|, the generated PDF will contain a single mark that spans
// all of them.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_AddMark(FPDF_PAGEOBJECT page_object, FPDF_PAGEOBJECTMARK mark);
```
