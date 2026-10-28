---
name: pdfium/public/mark-new-public-apis-experimental
description: When introducing or modifying public C API declarations in public/*.h, provide complete documentation comments tagged with // Experimental API. and modify experimental signatures directly
rubric: readability
severity: should_fix
---

**Rule.** Document all newly added public API functions, macros, constants,
flags, types, struct fields, and interface versions in public headers
(`public/*.h`) with comments describing behavior, parameters, and return values,
starting with `// Experimental API.` (or an experimental comment tag like `//
Experimental.`). When extending or modifying an existing experimental API,
modify the existing function signature directly (e.g. by adding parameters)
rather than creating a new function variant for backward compatibility, as
experimental APIs carry no stability guarantees.

**Why.** PDFium's public headers define the contract for external embedders and
require all new public C APIs, macros, flags, and interface versions to be
documented and start as experimental. Documenting parameters and return values
ensures embedders understand API usage, while experimental tagging and direct
signature modifications preserve maintainer flexibility to refine APIs without
accumulating backward-compatibility bloat.

## Examples

Bad:

```cpp
// 1. Missing doc comment and experimental tag on new public API:
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_AddExistingMark(FPDF_PAGEOBJECT page_object,
                            FPDF_PAGEOBJECTMARK mark);

// 2. Missing experimental tag on new macro or struct interface version:
#define FPDF_SUBSET_NEW_FONTS (1 << 3)

// Version 1: Traditional behavior - calls EnumFonts during initialization.
// Version 2: Per-request behavior - skips EnumFonts, relies on MapFont.
int version;

// 3. Adding a new variant instead of modifying the experimental signature:
FPDF_EXPORT FPDF_BITMAP FPDF_CALLCONV
FPDFImageObj_GetRenderedBitmapWithBitmapFormat(FPDF_DOCUMENT document,
                                               FPDF_PAGE page,
                                               FPDF_PAGEOBJECT image_object,
                                               int bitmap_format);
// Experimental API.
FPDF_EXPORT FPDF_BITMAP FPDF_CALLCONV
FPDFImageObj_GetRenderedBitmap(FPDF_DOCUMENT document,
                               FPDF_PAGE page,
                               FPDF_PAGEOBJECT image_object);
```

Good:

```cpp
// 1. Complete doc comment with experimental tag, parameters, and return value:
// Experimental API.
// Add an existing content mark to a |page_object|.
//
//   page_object - handle to a page object.
//   mark        - handle to a mark object.
//
// Returns true on success, or false on failure.
FPDF_EXPORT FPDF_BOOL FPDF_CALLCONV
FPDFPageObj_AddExistingMark(FPDF_PAGEOBJECT page_object,
                            FPDF_PAGEOBJECTMARK mark);

// 2. Tagging new macro or struct interface version as experimental:
// Experimental.
#define FPDF_SUBSET_NEW_FONTS (1 << 3)

// Version 1: Traditional behavior - calls EnumFonts during initialization.
// Version 2: Per-request behavior - skips EnumFonts, relies on MapFont.
//            Experimental: Subject to change based on feedback.
int version;

// 3. Modifying the experimental API directly:
// Experimental API.
FPDF_EXPORT FPDF_BITMAP FPDF_CALLCONV
FPDFImageObj_GetRenderedBitmap(FPDF_DOCUMENT document,
                               FPDF_PAGE page,
                               FPDF_PAGEOBJECT image_object,
                               int bitmap_format);
```
