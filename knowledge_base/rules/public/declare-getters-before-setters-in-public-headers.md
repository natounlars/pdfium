---
name: pdfium/public/declare-getters-before-setters-in-public-headers
description: When adding or organizing paired getter and setter functions in public C API headers (public/*.h), declare the getter before the setter
rubric: readability
severity: nit
---

**Rule.** In public C API headers (`public/*.h`) and interface declarations,
declare paired getter and setter functions consistently by placing the getter
function before its corresponding setter function. Maintain the same declaration
order in corresponding implementation files.

**Why.** Placing getter functions before setter functions establishes a
consistent, predictable organization across PDFium's public C API headers.
Consistent ordering improves readability, makes paired accessors easier to
locate for embedders, and aligns with conventions across the codebase.

## Examples

Bad:

```cpp
// Bad: Setter declared before the corresponding getter.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFCatalog_SetLanguage(FPDF_DOCUMENT document, FPDF_BYTESTRING language);

FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFCatalog_GetLanguage(FPDF_DOCUMENT document,
                        FPDF_WCHAR* buffer,
                        unsigned long buflen);
```

Good:

```cpp
// Good: Getter declared before the corresponding setter.
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFCatalog_GetLanguage(FPDF_DOCUMENT document,
                        FPDF_WCHAR* buffer,
                        unsigned long buflen);

FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFCatalog_SetLanguage(FPDF_DOCUMENT document, FPDF_BYTESTRING language);
```
