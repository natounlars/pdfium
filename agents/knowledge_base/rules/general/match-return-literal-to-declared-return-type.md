---
name: pdfium/match-return-literal-to-declared-return-type
description: When returning literal values from functions with integer, unsigned, or pointer return types, return matching literals like 0 or nullptr instead of booleans
rubric: readability
severity: should_fix
---

**Rule.** Do not return boolean literals (`false` or `true`) from functions
declared with non-boolean return types (such as `int`, `unsigned`, `size_t`,
`uint32_t`, or pointer types). Return an appropriately typed literal (such as
`0`, `0u`, `-1`, or `nullptr`) matching the function's declared signature and
API contract rather than relying on implicit conversions.

**Why.** Returning boolean literals from non-boolean functions relies on
implicit type conversions (`false` to `0`, `true` to `1`), obscures the
function's actual return type, and misleads readers about whether the function
returns a boolean status flag, an error code, or a numeric count/value.

## Examples

Bad:

```cpp
unsigned LineClip(float w, float h, ...) {
#if defined(PDF_USE_AGG)
  return pdfium::agg::clip_liang_barsky<float>(w, h, ...);
#else
  return false;  // BAD: returns boolean literal from unsigned function.
#endif
}

FPDF_EXPORT int FPDF_CALLCONV FPDFBookmark_GetCount(FPDF_BOOKMARK bookmark) {
  if (!bookmark) {
    return false;  // BAD: returns boolean literal from int-returning function.
  }
  CPDF_Bookmark cBookmark(CPDFDictionaryFromFPDFBookmark(bookmark));
  return cBookmark.GetCount();
}
```

Good:

```cpp
unsigned LineClip(float w, float h, ...) {
#if defined(PDF_USE_AGG)
  return pdfium::agg::clip_liang_barsky<float>(w, h, ...);
#else
  return 0u;  // GOOD: returns matching unsigned literal.
#endif
}

FPDF_EXPORT int FPDF_CALLCONV FPDFBookmark_GetCount(FPDF_BOOKMARK bookmark) {
  if (!bookmark) {
    return 0;  // GOOD: returns matching integer literal.
  }
  CPDF_Bookmark cBookmark(CPDFDictionaryFromFPDFBookmark(bookmark));
  return cBookmark.GetCount();
}
```
