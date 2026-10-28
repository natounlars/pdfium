---
name: pdfium/public/omit-redundant-type-names-in-c-api-suffixes
description: When naming public C API functions with object type or module prefixes (FPDF<Type>_), omit redundant type names from operation or property suffixes
rubric: readability
severity: should_fix
---

**Rule.** In public C API function declarations and definitions (`public/*.h`,
`fpdfsdk/`), do not redundantly repeat the object type or module prefix in the
function's verb or property suffix (e.g., use `FPDFAttachment_SetDescription`,
not `FPDFAttachment_SetAttachmentDesc`; `FPDFBookmark_GetTitle`, not
`FPDFBookmark_GetBookmarkTitle`). Keep function suffixes concise and focused on
the action or property, relying on the `FPDF<Type>_` prefix to establish scope.

**Why.** Public C API functions are already scoped by their type or module
prefix (such as `FPDF<Type>_` or `FPDFDoc_`). Repeating the type noun in the
suffix introduces unnecessary verbosity and violates PDFium's public API naming
consistency conventions.

## Examples

Bad:

```cpp
// Bad: Redundantly repeats the type noun in the function suffix.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFAttachment_SetAttachmentDesc(FPDF_ATTACHMENT attachment,
                                 FPDF_WIDESTRING value);

FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFBookmark_GetBookmarkTitle(FPDF_BOOKMARK bookmark,
                              void* buffer,
                              unsigned long buflen);
```

Good:

```cpp
// Good: Omits redundant type names from operation and property suffixes.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFAttachment_SetDescription(FPDF_ATTACHMENT attachment,
                              FPDF_WIDESTRING value);

FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFBookmark_GetTitle(FPDF_BOOKMARK bookmark,
                      void* buffer,
                      unsigned long buflen);
```
