---
name: pdfium/public/document-default-state-on-public-api-setters
description: When adding or documenting public C API setters or state configuration functions in public headers, explicitly document the object's initial or default state
rubric: readability
severity: nit
---

**Rule.** In public C API header documentation comments (`public/*.h`), when
adding or documenting setter, configuration, or state-altering functions,
explicitly document the initial or default state the object assumes before or
without invoking the function. Specify whether the baseline state persists
unless explicitly changed.

**Why.** Public C API handles are opaque to external embedders. Documenting
baseline and initial object states in public headers ensures callers know what
defaults apply without needing to inspect internal implementation code or call
redundant configuration setters.

## Examples

Bad:

```cpp
// Experimental API.
// Sets if |page_object| is active within page.
//
//   page_object - handle to a page object.
//   active      - a boolean specifying if the object is active.
//
// Returns TRUE on success.
//
// When |active| is false, this makes the |page_object| be ignored for rendering.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_SetIsActive(FPDF_PAGEOBJECT page_object, FPDF_BOOL active);
```

Good:

```cpp
// Experimental API.
// Sets if |page_object| is active within page.
//
//   page_object - handle to a page object.
//   active      - a boolean specifying if the object is active.
//
// Returns TRUE on success.
//
// Page objects all start in the active state by default, and remain in that
// state unless this function is called.
//
// When |active| is false, this makes the |page_object| be ignored for rendering.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_SetIsActive(FPDF_PAGEOBJECT page_object, FPDF_BOOL active);
```
