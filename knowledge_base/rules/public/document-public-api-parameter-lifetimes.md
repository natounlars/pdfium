---
name: pdfium/public/document-public-api-parameter-lifetimes
description: When documenting handle ownership, lifetimes, or multi-handle parameters in public C API headers, state success/failure lifecycles and same-document requirements
rubric: readability
severity: should_fix
---

**Rule.** In public API header comments (`public/*.h`), explicitly document
ownership, lifetime, origin/provenance, same-document associations, and
destruction semantics for returned handles and passed-in parameters. When
transferring ownership (whether to the caller or back to PDFium), explicitly
specify the parameter's lifetime and ownership semantics on both success and
failure return paths (e.g., `Ownership of |page_object| transfers to |page| on
success. |page_object| is freed on failure.`), name the specific parameter whose
ownership is transferred, state how valid input handles are obtained, and
specify the cleanup function (e.g., `FPDFPageObj_Destroy()`) or receiver
lifecycle rather than using vague phrasing like 'automatically freed' or
ambiguous pronouns like 'it'. When returning non-owning handles or pointers,
state what parent handle or scope governs validity (e.g., `The handle remains
valid as long as |parent| remains valid`). When specifying parameter lifetime
requirements, state precise lifecycle bounds (e.g., `must remain valid until the
returned <HANDLE> is closed`) rather than using vague phrasing like `must
outlive`. When a function accepts multiple object handles, explicitly document
whether they must be associated with the same document, preferring same-document
constraints over fragile cross-document lifetime caveats.

**Why.** Public C API handles are opaque and lack C++ smart pointer or RAII
guarantees. External embedders rely entirely on header documentation to
understand handle provenance, same-document requirements, ownership transfer
semantics on both success and failure return paths, governing parent lifetimes,
and destruction obligations; vague lifecycle phrasing, missing handle origins,
unclear success/failure disposal conditions, ambiguous pronouns, or
cross-document lifetime assumptions leave callers uncertain about resource
management, leading to memory leaks, double-frees, and use-after-free bugs.

## Examples

Bad:

```cpp
// Variant 1: Ownership transfer missing success condition and specific parameter name
// Returns TRUE on success.
//
// Ownership of the removed |page_object| is transferred to the caller.
// Call FPDFPageObj_Destroy() on the removed page_object to free it.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFFormObj_RemoveObject(FPDF_PAGEOBJECT form_object,
                         FPDF_PAGEOBJECT page_object);

// Variant 2: Ownership transferred to PDFium without failure lifecycle or origin
//   page_object - handle to a page object. The |page_object| will be
//                 automatically freed.
// Returns true if successful.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPage_InsertObject(FPDF_PAGE page, FPDF_PAGEOBJECT page_object);

// Variant 3: Vague lifecycle phrasing
// The FPDF_FORMFILLINFO passed in via |formInfo| must outlive the
// returned FPDF_FORMHANDLE.
FPDF_EXPORT FPDF_FORMHANDLE FPDF_CALLCONV
FPDFDOC_InitFormFillEnvironment(FPDF_DOCUMENT document,
                                FPDF_FORMFILLINFO* formInfo);

// Variant 4: Non-owning handle missing governing parent handle
// Returns a handle to the value associated with the input, if any.
// Returns NULL on failure. The caller does not own the handle.
FPDF_EXPORT FPDF_STRUCTELEMENT_ATTR_VALUE FPDF_CALLCONV
FPDF_StructElement_Attr_GetValue(FPDF_STRUCTELEMENT_ATTR struct_attribute,
                                 FPDF_BYTESTRING name);

// Variant 5: Multi-handle API exposing fragile cross-document lifetime caveats
// Note: |mark| param names use interned strings owned by the source document,
// so that original document must stay alive to add |mark| to |page_object|.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_AddExistingMark(FPDF_PAGEOBJECT page_object,
                            FPDF_PAGEOBJECTMARK mark);
```

Good:

```cpp
// Variant 1: Explicitly state ownership transfer on success and name target
// Returns TRUE on success.
//
// On success, ownership of the removed |page_object| is transferred to the
// caller. Call FPDFPageObj_Destroy() on the removed page_object to free it.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFFormObj_RemoveObject(FPDF_PAGEOBJECT form_object,
                         FPDF_PAGEOBJECT page_object);

// Variant 2: Explicitly state ownership on success and failure with origin
//   page_object - handle to a page object as previously obtained by
//                 FPDFPageObj_CreateNew{Path|Rect}() or
//                 FPDFPageObj_New{Text|Image}Obj(). Ownership of |page_object|
//                 transfers to |page| on success. |page_object| is freed on
//                 failure.
// Returns true if successful.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPage_InsertObject(FPDF_PAGE page, FPDF_PAGEOBJECT page_object);

// Variant 3: Explicit lifecycle condition
// The FPDF_FORMFILLINFO passed in via |formInfo| must remain valid until
// the returned FPDF_FORMHANDLE is closed.
FPDF_EXPORT FPDF_FORMHANDLE FPDF_CALLCONV
FPDFDOC_InitFormFillEnvironment(FPDF_DOCUMENT document,
                                FPDF_FORMFILLINFO* formInfo);

// Variant 4: Explicitly specify governing parent handle
// Returns a handle to the value associated with the input, if any.
// Returns NULL on failure. The caller does not own the handle.
// The handle remains valid as long as |struct_attribute| remains valid.
FPDF_EXPORT FPDF_STRUCTELEMENT_ATTR_VALUE FPDF_CALLCONV
FPDF_StructElement_Attr_GetValue(FPDF_STRUCTELEMENT_ATTR struct_attribute,
                                 FPDF_BYTESTRING name);

// Variant 5: Explicitly require same-document association
// The handles are all owned by the library. The |page_object| and |mark|
// params must be associated with the same document.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_AddExistingMark(FPDF_PAGEOBJECT page_object,
                            FPDF_PAGEOBJECTMARK mark);
```
