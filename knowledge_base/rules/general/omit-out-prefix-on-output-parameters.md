---
name: pdfium/omit-out-prefix-on-output-parameters
description: When declaring output pointer or reference parameters, name them directly without redundant out_ prefixes unless needed to disambiguate from input parameters
rubric: readability
severity: nit
---

**Rule.** In function declarations and definitions, name output pointer or
reference parameters directly after the value or entity they receive (e.g.,
active, matrix, width). Do not add an out_ prefix (or out, pOut) unless
necessary to disambiguate the output parameter from an existing input parameter
with the same name.

**Why.** An out_ prefix is redundant in function signatures because
pointer/reference types and parameter documentation already indicate output
parameters. Direct naming keeps signatures clean and consistent with
project-wide naming conventions, while reserving prefixes solely for cases where
input and output names would otherwise collide.

## Examples

Bad:

```cpp
// Redundant out_ prefix when output parameter names are unambiguous.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_GetIsActive(FPDF_PAGEOBJECT page_object, FPDF_BOOL* out_active);

bool ParseDimensions(const ByteString& input, int* out_width, int* out_height);
```

Good:

```cpp
// Direct parameter names for unambiguous output pointers.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_GetIsActive(FPDF_PAGEOBJECT page_object, FPDF_BOOL* active);

bool ParseDimensions(const ByteString& input, int* width, int* height);
```
