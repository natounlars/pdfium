---
name: pdfium/public/document-public-api-failure-and-invalid-input-return-values
description: When documenting public C API declarations in public/*.h, describe parameter nullability, return values, buffer mutation, out-parameters, valid values, prerequisites, failure modes, and units
rubric: readability
severity: should_fix
---

**Rule.** In public API header comments (`public/*.h`), describe the semantic
meaning and exact success/failure conditions of return values rather than
redundantly stating return types. Explicitly document parameter nullability
(whether pointer and handle parameters must not be NULL or may be NULL),
parameter ownership, valid ranges, prerequisites and dependencies between
configuration options or struct fields, out-parameter population conditions
(accurately stating when output pointers are populated on success vs. failure),
buffer-mutation and size-querying semantics when buffers are null or undersized
(specifying whether |buffer| may be NULL to query data size, whether
|out_buflen| or return values are set when |buffer| is NULL or undersized, and
whether |buffer| remains unmodified or truncated), non-obvious return values or
units (such as byte counts including null terminators), and error return values
(such as `0`, `-1`, `FALSE`, or `NULL`). Clarify domain-specific terms, avoid
internal assertion jargon like `CHECK()`, and specify exact output targets
affected by configuration options.

**Why.** Public headers define PDFium's C API contract for external embedders
who rely solely on header documentation for memory allocation, buffer
management, and error handling. Clearly specifying parameter nullability
contracts, return value semantics, out-parameter population conditions,
buffer-mutation and size-querying behavior (avoiding buffer overruns or misuse
of two-pass sizing), units, valid inputs, configuration prerequisites, failure
modes in standard user-facing terms, and exact targets prevents integration
bugs, memory safety hazards, null pointer dereferences, and ambiguity across
embedder integration paths.

## Examples

Bad:

```cpp
// Variant 1: Redundant return type description
// Return value:
//          FPDF_BOOL.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV FPDF_RenderPage(...);

// Variant 2: Undocumented buffer nullability and undersized buffer handling
// buffer       - buffer for holding the ICC profile data.
// buflen       - length of the buffer in bytes.
// out_buflen   - pointer to variable that will receive the minimum buffer
//                size in bytes to contain the ICC profile data.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataDecoded(FPDF_PAGEOBJECT image_object,
                                      void* buffer,
                                      size_t buflen,
                                      size_t* out_buflen);

// Variant 3: Unexplained magic number return for empty strings
// Returns the length of the string value in bytes.
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFAnnot_GetFormAdditionalActionJavaScript(FPDF_FORMHANDLE hHandle,
                                            FPDF_ANNOTATION annot,
                                            int event,
                                            FPDF_WCHAR* buf,
                                            unsigned long buflen);

// Variant 4: Undocumented buffer mutation and out_buflen sizing behavior
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataRaw(FPDF_PAGEOBJECT image_object,
                                  FPDF_PAGE page,
                                  void* buffer,
                                  unsigned long buflen,
                                  unsigned long* out_buflen);

// Variant 5: Internal assertion jargon and undocumented valid values
// Explicit specification of renderer to use.
FPDF_RENDERER_TYPE m_RendererType;

// Variant 6: Missing prerequisite / dependency documentation on configuration field
// Explicit specification of font library to use.
FPDF_FONT_BACKEND_TYPE m_FontLibraryType;

// Variant 7: Ambiguous domain-specific term in return description
// Returns the number of bytes in the base name on success, 0 on error.
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFText_GetFontBaseName(FPDF_PAGEOBJECT text_object,
                         char* buffer,
                         unsigned long length);

// Variant 8: Misleading out-parameter population condition
//   out_buflen   - Pointer to receive size in bytes; set if |buffer| is NULL.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFColorSpace_GetICCProfileData(FPDF_COLORSPACE color_space,
                                 void* buffer,
                                 size_t buflen,
                                 size_t* out_buflen);
```

Good:

```cpp
// Variant 1: Describe semantic meaning and conditions for return values
// Return value:
//          True if the page is rendered successfully, false otherwise.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV FPDF_RenderPage(...);

// Variant 2: Document buffer nullability, out-length population, and unmodified semantics
// buffer       - Buffer to receive ICC profile data; may be NULL if querying
//                required size via |out_buflen|.
// buflen       - Length of the buffer in bytes. Ignored if |buffer| is NULL.
// out_buflen   - Pointer to receive the ICC profile data size in bytes; must
//                not be NULL. Will be set if |buffer| is NULL or too small.
// |buffer| is only modified if an ICC profile exists and |buflen| is sufficient.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataDecoded(FPDF_PAGEOBJECT image_object,
                                      void* buffer,
                                      size_t buflen,
                                      size_t* out_buflen);

// Variant 3: Explicitly explain non-obvious return values and null terminator
// If there is no JavaScript for |event| in |annot|, an empty string is
// written to |buf| and 2 is returned, denoting the size of the null terminator.
// Returns the length of the string value in bytes, including the 2-byte null terminator.
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFAnnot_GetFormAdditionalActionJavaScript(FPDF_FORMHANDLE hHandle,
                                            FPDF_ANNOTATION annot,
                                            int event,
                                            FPDF_WCHAR* buf,
                                            unsigned long buflen);

// Variant 4: Specify return condition, out_buflen behavior, and buffer mutation
// |buffer| is only modified if ICC profile exists and |buflen| is sufficient.
// |buffer| may be NULL to query required size via |out_buflen|.
// |out_buflen| must not be NULL.
// Returns true if |out_buflen| is non-null and an ICC profile exists.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFImageObj_GetIccProfileDataRaw(FPDF_PAGEOBJECT image_object,
                                  FPDF_PAGE page,
                                  void* buffer,
                                  unsigned long buflen,
                                  unsigned long* out_buflen);

// Variant 5: Explicitly document valid values and failure consequences in standard terms
// Explicit specification of renderer to use. Only valid for builds which
// include support for multiple renderers. For such builds, |m_RendererType|
// must be a valid value or else the initialization will fail with an immediate crash.
FPDF_RENDERER_TYPE m_RendererType;

// Variant 6: Explicitly document dependency on another configuration setting
// Explicit specification of font library to use when |m_RendererType| is set
// to |FPDF_RENDERERTYPE_SKIA|.
FPDF_FONT_BACKEND_TYPE m_FontLibraryType;

// Variant 7: Clarify domain-specific or potentially ambiguous terminology
// Returns the number of bytes in the base name (including the trailing NUL
// character) on success, 0 on error. The base name is typically the font's
// PostScript name.
FPDF_EXPORT unsigned long FPDF_CALLCONV
FPDFText_GetFontBaseName(FPDF_PAGEOBJECT text_object,
                         char* buffer,
                         unsigned long length);

// Variant 8: Accurately state when out-parameters are populated
//   out_buflen   - Pointer to receive the ICC profile data size in bytes; must
//                  not be NULL. Will be set if this API returns true.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFColorSpace_GetICCProfileData(FPDF_COLORSPACE color_space,
                                 void* buffer,
                                 size_t buflen,
                                 size_t* out_buflen);
```
