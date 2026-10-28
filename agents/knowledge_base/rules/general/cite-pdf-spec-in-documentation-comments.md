---
name: pdfium/cite-pdf-spec-in-documentation-comments
description: When documenting code against specifications or defining types, cite normative ISO 32000 editions with section/table numbers, clarify internal vs spec-defined values, and document workaround rationales
rubric: readability
severity: nit
---

**Rule.** When documenting classes, structs, enums, `enum class` types,
constants, data structures, public APIs, dictionary keys, or algorithms that
represent PDF specification concepts or syntax, cite the normative ISO standard
edition (e.g., `ISO 32000-1:2008` or `ISO 32000-2:2020`) along with the specific
section, table, or clause number. Do not cite legacy Adobe PDF Reference manuals
(such as the PDF 1.7 Reference) or use bare section/table numbers without
specifying the ISO edition. When spec-defined numeric values or enum entries
must match the format specification, explicitly state that values must not be
changed, renumbered, or reordered; conversely, when types or enum values
represent internal engine state, explicitly clarify that they are internal and
not part of the PDF specification. Additionally, when implementing clamping,
fallbacks, or workarounds for real-world document errors and out-of-spec data,
provide both the ISO specification citation for the baseline requirement and the
rationale for tolerating the defect.

**Why.** PDFium standardizes on ISO 32000-1:2008 (and ISO 32000-2:2020 for PDF
2.0) as its authoritative specification. Section and table numbers frequently
differ between legacy Adobe PDF Reference editions and ISO standards, as well as
between ISO revisions. Explicit ISO citations establish the authoritative source
of truth for embedders and maintainers. Clarifying whether types and enums
reflect fixed external specification values (which must not be renumbered) or
internal engine state informs maintainers whether they can safely refactor or
extend definitions without breaking format conformance. Furthermore, documenting
both the spec citation and the rationale when tolerating malformed input
clarifies that lenient parsing or clamping is an intentional compatibility
workaround rather than an oversight.

## Examples

Bad:

```cpp
// Bad: Citing legacy Adobe PDF Reference instead of ISO standard.
// PDF 1.7 Reference, Table 226.
constexpr uint32_t kQuaddingFlag = 0;

// Bad: Ambiguous whether enum represents spec-defined values or internal state.
enum class Alignment {
  kLeft = 0,
  kCenter = 1,
  kRight = 2,
};

// Bad: Missing ISO citation on public API dictionary key.
// Sets the string value for "/Desc" in the file specification dictionary.
FPDF_EXPORT FPDF_BOOL FPDFAttachment_SetStringValue(...);

// Bad: Workaround or clamping without spec citation and rationale.
// Don't trust /Count; /Kids may contain null objects.
RetainPtr<CPDF_Array> kids = pages_dict->GetMutableArrayFor("Kids");
```

Good:

```cpp
// Good: Citing explicit ISO standard and table number, noting fixed values.
// ISO 32000-1:2008 spec, Table 226 ("Q" entry). Do not change or reorder.
enum class Alignment {
  kLeft = 0,
  kCenter = 1,
  kRight = 2,
};

// Good: Explicitly documents internal engine state.
// Note: This is an internal engine state, not part of the PDF specification.
enum class TextDirection { kAuto, kLeftToRight, kRightToLeft };

// Good: Citing normative ISO section for dictionary keys.
// Sets "/Desc" in the file specification dictionary (ISO 32000-1:2008 section 7.11.3).
FPDF_EXPORT FPDF_BOOL FPDFAttachment_SetStringValue(...);

// Good: Citing spec requirement alongside workaround rationale.
// Required per ISO 32000-1:2008 table 29, but tolerate invalid /Count when
// /Kids contains null objects. Count valid kids below.
RetainPtr<CPDF_Array> kids = pages_dict->GetMutableArrayFor("Kids");
```
