---
name: pdfium/fpdfsdk/fpdfsdk-pass-zero-buffer-length-when-querying-size-with-null
description: When querying required buffer size with a null buffer in PDFium C API calls, pass 0 for the length parameter instead of non-zero lengths
rubric: correctness
severity: should_fix
---

**Rule.** When calling PDFium C APIs that accept an output buffer and length
pair (such as FPDFTextObj_GetText, FPDFAnnot_GetStringValue, or
FPDFBookmark_GetTitle) to query the required buffer size, pass nullptr for the
buffer and 0 for the length parameter. Do not pass a non-zero length, loop
index, or intended capacity alongside a null buffer pointer.

**Why.** PDFium's public C API two-pass sizing convention requires (nullptr, 0)
to query the required buffer size. Passing a non-zero length alongside nullptr
violates buffer precondition invariants and risks null-pointer dereferences if
the API assumes a non-zero length indicates an allocated buffer.

## Examples

Bad:

```cpp
// Passing loop variable or non-zero length when buffer is null to query size:
unsigned long size =
    FPDFTextObj_GetText(text_object, text_page.get(), nullptr, i);

unsigned long buf_len =
    FPDFBookmark_GetTitle(bookmark, nullptr, 256);
```

Good:

```cpp
// Pass nullptr and 0 when querying required buffer size:
unsigned long size =
    FPDFTextObj_GetText(text_object, text_page.get(), nullptr, 0);

unsigned long buf_len =
    FPDFBookmark_GetTitle(bookmark, nullptr, 0);
```
