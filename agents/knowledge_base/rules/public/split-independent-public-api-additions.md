---
name: pdfium/public/split-independent-public-api-additions
description: When adding multiple new public APIs or distinct features, split each independent API into its own focused CL rather than bundling them
rubric: change_scope
severity: blocking
---

**Rule.** Do not bundle multiple independent public API additions or distinct
features into a single CL. Split each new public API (along with its
implementation, documentation, and tests) into a dedicated, focused CL to
simplify code review and reduce risk.

**Why.** Bundling multiple public APIs expands the review scope, makes reasoning
about each API's design and invariants harder, and prevents landing independent
APIs separately if one requires revisions or design discussion.

## Examples

Bad:

```cpp
// In one CL: adding both image pixel size and mask pixel size APIs
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetImagePixelSize(FPDF_PAGEOBJECT image_object,
                               unsigned int* width,
                               unsigned int* height);
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetMaskPixelSize(FPDF_PAGEOBJECT image_object,
                              unsigned int* width,
                              unsigned int* height);
```

Good:

```cpp
// In this CL: only adding image pixel size API
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetImagePixelSize(FPDF_PAGEOBJECT image_object,
                               unsigned int* width,
                               unsigned int* height);
// FPDFImageObj_GetMaskPixelSize is split into a separate follow-up CL.
```
