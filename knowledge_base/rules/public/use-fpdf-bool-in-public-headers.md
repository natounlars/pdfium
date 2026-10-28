---
name: pdfium/public/use-fpdf-bool-in-public-headers
description: When declaring boolean parameters, return types, or struct fields in public C API headers (public/*.h), use FPDF_BOOL instead of C++ bool
rubric: readability
severity: should_fix
---

**Rule.** In public C API headers (`public/*.h`), use `FPDF_BOOL` rather than
C++ `bool` for all boolean return types, parameter types, and struct members.
Ensure public function signatures and type definitions remain compatible with C
callers and language bindings.

**Why.** PDFium's public headers expose an `extern "C"` interface for external
embedders and language bindings. Using C++ `bool` breaks C compatibility and
creates ABI inconsistencies, whereas `FPDF_BOOL` (defined as `typedef int
FPDF_BOOL`) provides a standard, portable boolean type across all platforms and
C consumers.

## Examples

Bad:

```cpp
FPDF_EXPORT bool FPDF_CALLCONV FPDF_RenderPage(HDC dc,
                                               FPDF_PAGE page,
                                               int start_x,
                                               int start_y,
                                               int size_x,
                                               int size_y,
                                               int rotate,
                                               int flags);
```

Good:

```cpp
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV FPDF_RenderPage(HDC dc,
                                                    FPDF_PAGE page,
                                                    int start_x,
                                                    int start_y,
                                                    int size_x,
                                                    int size_y,
                                                    int rotate,
                                                    int flags);
```
