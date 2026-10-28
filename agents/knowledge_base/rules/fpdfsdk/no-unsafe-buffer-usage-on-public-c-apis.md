---
name: pdfium/fpdfsdk/no-unsafe-buffer-usage-on-public-c-apis
description: When declaring or implementing public C API functions (FPDF_EXPORT), do not annotate them or add comments suggesting internal C++ macros like UNSAFE_BUFFER_USAGE
rubric: readability
severity: should_fix
---

**Rule.** Do not annotate public C API functions (FPDF_EXPORT) or add comments
suggesting annotating them with internal C++ safety attributes such as
UNSAFE_BUFFER_USAGE. Keep public C API declarations and definitions free of
C++-specific attribute macros, wrapping unsafe buffer operations within internal
implementation helpers or UNSAFE_BUFFERS() blocks instead.

**Why.** PDFium's public C API (FPDF_EXPORT) provides an extern "C" interface
for external embedders and foreign language bindings that cannot consume
C++-specific attributes or internal compiler macros. Internal buffer safety
annotations (UNSAFE_BUFFER_USAGE) belong only on internal C++ functions, while
public functions handle raw pointer boundaries via internal UNSAFE_BUFFERS(...)
blocks or SpanFromFPDFApiArgs() conversions.

## Examples

Bad:

```cpp
// Should be UNSAFE_BUFFER_USAGE.
FPDF_EXPORT FPDF_RESULT FPDF_CALLCONV FPDF_BStr_Set(FPDF_BSTR* bstr,
                                                    const char* cstr,
                                                    int length) {
  // ...
}
```

Good:

```cpp
FPDF_EXPORT FPDF_RESULT FPDF_CALLCONV FPDF_BStr_Set(FPDF_BSTR* bstr,
                                                    const char* cstr,
                                                    int length) {
  if (!bstr || !cstr || length < 0) {
    return FPDF_RESULT_ERROR;
  }
  auto src_span = UNSAFE_BUFFERS(pdfium::span(cstr, static_cast<size_t>(length)));
  // ...
}
```
