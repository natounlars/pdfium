---
name: pdfium/fpdfsdk/use-fpdf-wchar-and-sizeof-for-public-api-wide-strings
description: When interacting with public FPDF APIs, use public FPDF typedefs, sizeof(FPDF_WCHAR), GetFPDFWideString, and GetFPDFWideStringBuffer rather than primitive types, raw casts, or magic numbers
rubric: readability
severity: should_fix
---

**Rule.** When declaring buffers, arrays, containers (such as
`std::vector<FPDF_WCHAR>`), span parameters (`pdfium::span<const FPDF_WCHAR>`),
or variables passed to or returned from public `FPDF_*` C APIs, use
corresponding public typedefs (such as `FPDF_WCHAR`, `FPDF_DWORD`, `FPDF_BOOL`,
`FPDF_BYTESTRING`, or `FPDF_WIDESTRING`) rather than raw primitive types (such
as `uint16_t`, `unsigned short`, `char16_t`, or `unsigned long`). When passing
wide strings to APIs expecting `FPDF_WIDESTRING`, use `GetFPDFWideString()`
(producing a `ScopedFPDFWideString`) from `testing/fx_string_testhelpers.h`
rather than `reinterpret_cast<FPDF_WIDESTRING>` on `wchar_t` literals.
Additionally, when calculating wide-character buffer sizes, character counts, or
byte-alignment checks, use `sizeof(FPDF_WCHAR)` rather than the magic number 2
or `sizeof(unsigned short)`, and prefer the `GetFPDFWideStringBuffer()` helper
when allocating vector buffers from byte counts in tests.

**Why.** Public C API entry points define their parameter and buffer types via
explicit public typedefs like `FPDF_WCHAR` (UTF-16LE unsigned short),
`FPDF_WIDESTRING` (const FPDF_WCHAR*), and `FPDF_DWORD`. On non-Windows
platforms, `wchar_t` is 4 bytes (UTF-32), so direct
`reinterpret_cast<FPDF_WIDESTRING>` on `L"..."` literals corrupts string
encoding and memory layout across platforms. Using primitive types like
`uint16_t` or `unsigned short`, hardcoding magic number 2, or performing manual
sizeof division obscures the API contract, risks platform type mismatches, and
adds unnecessary sizing boilerplate. Helpers like `GetFPDFWideString()` and
`GetFPDFWideStringBuffer()` guarantee UTF-16LE encoding, validate alignment, and
ensure type consistency across public API boundaries.

## Examples

Bad:

```cpp
// Bad: Casting wchar_t literal breaks on POSIX (UTF-32 vs UTF-16LE).
FPDFText_SetText(text_obj, reinterpret_cast<FPDF_WIDESTRING>(L"Sample"));

// Bad: Using raw primitive types and magic number 2 for buffer allocation.
unsigned long len = FPDFAnnot_GetStringValue(annot, "T", nullptr, 0);
ASSERT_EQ(len % 2, 0U);
std::vector<uint16_t> buf(len / 2);
FPDFAnnot_GetStringValue(annot, "T", buf.data(), len);

// Bad: Raw primitive arrays and manual sizeof division instead of helpers.
uint16_t raw_buf[128];
FPDFPageObjMark_GetName(mark, raw_buf, sizeof(raw_buf), &name_len);
std::vector<unsigned short> lang_buf(size / sizeof(unsigned short));
FPDFCatalog_GetLanguage(catalog, lang_buf.data(), size);

// Bad: Declaring span parameters using raw unsigned short instead of FPDF_WCHAR.
void TestExtractedFont(pdfium::span<const unsigned short> expected);
```

Good:

```cpp
// Good: Use GetFPDFWideString() to produce UTF-16LE ScopedFPDFWideString.
ScopedFPDFWideString text = GetFPDFWideString(L"Sample");
FPDFText_SetText(text_obj, text.get());

// Good: Sizing and allocating buffers using FPDF_WCHAR and sizeof(FPDF_WCHAR).
unsigned long len = FPDFAnnot_GetStringValue(annot, "T", nullptr, 0);
ASSERT_EQ(len % sizeof(FPDF_WCHAR), 0U);
std::vector<FPDF_WCHAR> buf(len / sizeof(FPDF_WCHAR));
FPDFAnnot_GetStringValue(annot, "T", buf.data(), len);

// Good: Using public FPDF_WCHAR typedef and GetFPDFWideStringBuffer() helper.
FPDF_WCHAR raw_buf[128];
FPDFPageObjMark_GetName(mark, raw_buf, sizeof(raw_buf), &name_len);
std::vector<FPDF_WCHAR> lang_buf = GetFPDFWideStringBuffer(size);
FPDFCatalog_GetLanguage(catalog, lang_buf.data(), size);

// Good: Declaring span parameters using FPDF_WCHAR.
void TestExtractedFont(pdfium::span<const FPDF_WCHAR> expected);
```
