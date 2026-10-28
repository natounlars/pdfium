---
name: pdfium/public/concise-parameter-references-in-public-headers
description: In public API header doc comments (`public/*.h`), use direct, concise parameter references such as `|param|` instead of redundant phrasing like `the [type] at |param|`
rubric: readability
severity: nit
---

**Rule.** In public API header documentation comments (`public/*.h`), refer to
function parameters and handles directly by their delimited names (such as
`Remove |page_object| from |form_object|`). Avoid verbose or redundant phrasing
such as `the [type] at |param|`, which clutters doc comments and
mischaracterizes handle parameters as indices or locations.

**Why.** Public C API handles represent objects directly rather than container
indices or memory addresses. Directly referencing `|param|` keeps API
documentation concise, reads naturally, and maintains a consistent documentation
style across all public headers.

## Examples

Bad:

```cpp
// Remove the page object at |page_object| from |form_object|.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFFormObj_RemovePageObj(FPDF_PAGEOBJECT form_object,
                          FPDF_PAGEOBJECT page_object);
```

Good:

```cpp
// Remove |page_object| from |form_object|.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFFormObj_RemovePageObj(FPDF_PAGEOBJECT form_object,
                          FPDF_PAGEOBJECT page_object);
```
