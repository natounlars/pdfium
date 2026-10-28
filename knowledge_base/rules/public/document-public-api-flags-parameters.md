---
name: pdfium/public/document-public-api-flags-parameters
description: When documenting public C API functions with flags or options parameters in public headers, explicitly reference valid flag constants and default values
rubric: readability
severity: nit
---

**Rule.** In public C API header documentation comments (`public/*.h`), when
documenting functions taking `flags` or options parameters, explicitly
cross-reference the relevant defined constant or macro group (e.g. 'Flags above
that affect...' or naming the specific `FPDF_*` flag prefix) and specify valid
default values (such as passing `0` when no flags apply or for default
operation).

**Why.** Generic parameter descriptions such as 'Flags that affect how...' leave
embedders uncertain about which constants are valid and how options should be
passed. Explicitly referencing the defined flag constants and documenting
default values (e.g. passing 0) ensures public C API documentation is
unambiguous for external callers.

## Examples

Bad:

```cpp
// Function: FPDF_SaveAsCopy
//          flags           -   Flags that affect how the PDF gets saved.
//                              Pass in 0 when there are no flags.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDF_SaveAsCopy(FPDF_DOCUMENT document,
                FPDF_FILEWRITE* pFileWrite,
                FPDF_DWORD flags);
```

Good:

```cpp
// Function: FPDF_SaveAsCopy
//          flags           -   Flags above that affect how the PDF gets saved.
//                              Pass in 0 when there are no flags.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDF_SaveAsCopy(FPDF_DOCUMENT document,
                FPDF_FILEWRITE* pFileWrite,
                FPDF_DWORD flags);
```
