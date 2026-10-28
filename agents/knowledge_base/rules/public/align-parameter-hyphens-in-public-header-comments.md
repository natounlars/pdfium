---
name: pdfium/public/align-parameter-hyphens-in-public-header-comments
description: In public API headers (`public/*.h`), format doc comments with indented, unpiped parameter lists and aligned hyphens, using pipe delimiters (`|param|`) for inline prose references
rubric: readability
severity: nit
---

**Rule.** In public API header doc comments (`public/*.h`), follow PDFium's
concise doc comment formatting rather than legacy Foxit boilerplate section
headers (`Function:`, `Parameters:`, `Return value:`, `Comments:`). Start with a
brief function summary (or `// Experimental API.` tag) and describe return
values directly. Format parameter lists using two-space indented, unpiped
parameter names with vertically aligned separating hyphens (`-`). In prose
descriptions, delimit parameter and symbol references using pipe characters
(`|param|`) rather than backticks (`` `param` ``), quotes, or bare unquoted
identifiers.

**Why.** Public C API headers (`public/*.h`) maintain a standardized
documentation style across PDFium. Omitting legacy boilerplate headers keeps doc
comments concise, while tabular parameter formatting with unpiped names and
aligned hyphens improves scanability. Using pipe delimiters (`|param|`) for
inline symbol references ensures consistency with surrounding public headers and
supports code-indexing tools without introducing conflicting backtick notation.

## Examples

Bad:

```cpp
// Experimental API.
// Function: FPDF_GetOCGVisible
//           Get current visibility of `ocg` in document.
// Parameters:
//           |document|  - Handle to the document.
//           |ocg|       - Handle to the OCG object.
// Return value:
//           True if the OCG is visible, false otherwise.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDF_GetOCGVisible(FPDF_DOCUMENT document, FPDF_PAGEOBJECT ocg);

// Ownership of the removed page_object is transferred to caller.
// `page_object` must be of type FPDF_PAGEOBJ_IMAGE.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_SetImage(FPDF_PAGEOBJECT page_object);
```

Good:

```cpp
// Experimental API.
// Get current visibility of |ocg| in |document|.
//   document - Handle to the document.
//   ocg      - Handle to the OCG object.
// True if the OCG is visible, false otherwise.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDF_GetOCGVisible(FPDF_DOCUMENT document, FPDF_PAGEOBJECT ocg);

// Ownership of the removed |page_object| is transferred to caller.
// |page_object| must be of type FPDF_PAGEOBJ_IMAGE.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_SetImage(FPDF_PAGEOBJECT page_object);
```
