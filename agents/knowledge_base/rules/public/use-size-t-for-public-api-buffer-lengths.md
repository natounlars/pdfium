---
name: pdfium/public/use-size-t-for-public-api-buffer-lengths
description: When declaring buffer lengths, sizes, or counts in public C API headers (public/*.h), use size_t and size_t* instead of legacy unsigned long
rubric: readability
severity: should_fix
---

**Rule.** In public C API headers (`public/*.h`), use `size_t` for input buffer
lengths, byte counts, and allocation sizes, and `size_t*` for output length
pointers. Do not use legacy `unsigned long` or `unsigned long*` when declaring
new public functions or updating existing experimental APIs.

**Why.** PDFium's modern public C APIs use `size_t` (and `uint8_t*` for buffers)
rather than legacy C types like `unsigned long` for sizes and buffer lengths.
Standardizing on `size_t` matches modern C and C++ conventions, avoids
platform-specific size discrepancies between 32-bit and 64-bit systems, and
eliminates redundant type casts when interacting with C++ standard library and
span containers.

## Examples

Bad:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataDecoded(FPDF_PAGEOBJECT image_object,
                                      FPDF_PAGE page,
                                      uint8_t* buffer,
                                      unsigned long buflen,
                                      unsigned long* out_buflen);
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataDecoded(FPDF_PAGEOBJECT image_object,
                                      FPDF_PAGE page,
                                      uint8_t* buffer,
                                      size_t buflen,
                                      size_t* out_buflen);
```
