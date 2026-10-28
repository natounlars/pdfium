---
name: pdfium/public/prefer-byte-pointer-over-void-pointer-in-public-headers
description: When declaring buffer parameters in public C API headers (public/*.h), use concrete pointer types such as uint8_t* or FPDF_WCHAR* instead of void*
rubric: readability
severity: should_fix
---

**Rule.** In public C API declarations (`public/*.h`), use concrete pointer
types rather than untyped `void*` or `const void*` for buffer parameters. Use
`uint8_t*` (or `const uint8_t*`) for binary or byte buffers and `FPDF_WCHAR*`
for UTF-16LE wide string output buffers, ensuring signatures enable compiler
type checking and clarify element types.

**Why.** Using `void*` disables compiler type checking, permitting callers and
embedders to accidentally pass incompatible pointer types without compiler
diagnostics. Using concrete types like `uint8_t*` for raw byte data and
`FPDF_WCHAR*` for UTF-16LE character buffers enforces compile-time type safety
and clearly communicates expected buffer formats.

## Examples

Bad:

```cpp
// Bad: Using void* for byte or wide-character output buffers.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataRaw(FPDF_PAGEOBJECT image_object,
                                  FPDF_PAGE page,
                                  void* buffer,
                                  unsigned long buflen,
                                  unsigned long* out_buflen);

FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFCatalog_GetLanguage(FPDF_DOCUMENT document,
                        void* buffer,
                        unsigned long buflen);
```

Good:

```cpp
// Good: Using uint8_t* for byte buffers and FPDF_WCHAR* for UTF-16LE buffers.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataRaw(FPDF_PAGEOBJECT image_object,
                                  FPDF_PAGE page,
                                  uint8_t* buffer,
                                  unsigned long buflen,
                                  unsigned long* out_buflen);

FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFCatalog_GetLanguage(FPDF_DOCUMENT document,
                        FPDF_WCHAR* buffer,
                        unsigned long buflen);
```
