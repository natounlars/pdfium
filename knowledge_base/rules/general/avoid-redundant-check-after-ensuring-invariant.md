---
name: pdfium/avoid-redundant-check-after-ensuring-invariant
description: When preceding guards, prior dispatch, or class invariants guarantee a condition or non-null pointer, omit redundant checks, defensive ternaries, and dead branches
rubric: readability
severity: should_fix
---

**Rule.** Do not add or retain redundant runtime condition checks, defensive
null checks, ternary fallback expressions (`?:`), redundant `else if`
conditions, or dead branches when preceding statements, early returns, branch
dispatch, or established class invariants guarantee that a condition holds or
that a pointer/smart-pointer is non-null. In particular, omit redundant null
checks on member getters guaranteed non-null by PDFium class invariants (such as
`CPDF_Stream::GetDict()`, `CPDF_Stream::GetMutableDict()`,
`CPDF_Image::GetDocument()`, or `CPDF_IccProfile::GetStreamAcc()`). Access
members, invoke methods, fetch variant alternatives (via `std::get`), and access
optional values directly, or use `CHECK()` / `DCHECK()` to assert invariants
rather than creating dead runtime fallback branches.

**Why.** Redundant runtime checks, defensive ternaries, unnecessary `else if`
conditions, and dead fallback branches clutter control flow, add cognitive
overhead, and mislead readers into believing that null, uninitialized, or
alternative failure modes are possible when preceding guards or class invariants
already guarantee a valid state. PDFium core objects enforce strict invariants
by construction (e.g., every `CPDF_Stream` has an associated dictionary and
every `CPDF_Image` has a document); documenting these assumptions with `CHECK()`
or direct access is safer and clearer than adding dead defensive checks.

## Examples

Bad:

```cpp
// Redundant check on member getter guaranteed non-null by class invariant:
RetainPtr<const CPDF_Dictionary> stream_dict = file_stream->GetDict();
if (!stream_dict) {
  return false;
}
ByteString subtype = stream_dict->GetNameFor("Subtype");

// Redundant condition check and ternary after early-return guard:
if (!object_holder || !pdf_page) {
  return false;
}
CPDF_PageObject* page_obj = CPDFPageObjectFromFPDFPageObject(form_object);
if (page_obj) {
  page_obj->SetDirty(true);
}
CPDF_Document* doc = pdf_page ? pdf_page->GetDocument() : nullptr;

// Redundant else-if when prior branch exhausts all other possibilities:
if (start_char == '<') {
  HandleOpen();
} else if (start_char == '>') {
  HandleClose();
}

// Redundant variant check after initializing alternative:
if (!IsPattern()) {
  SetColorSpace(CPDF_ColorSpace::GetStockCS(CPDF_ColorSpace::Family::kPattern));
}
if (std::holds_alternative<std::unique_ptr<PatternValue>>(color_data_)) {
  auto& pattern = std::get<std::unique_ptr<PatternValue>>(color_data_);
  pattern->SetPattern(std::move(pattern_obj));
}
```

Good:

```cpp
// Access stream dictionary directly:
RetainPtr<const CPDF_Dictionary> stream_dict = file_stream->GetDict();
ByteString subtype = stream_dict->GetNameFor("Subtype");

// Direct access after guard validation without redundant checks or ternaries:
if (!object_holder || !pdf_page) {
  return false;
}
CPDF_PageObject* page_obj = CPDFPageObjectFromFPDFPageObject(form_object);
page_obj->SetDirty(true);
CPDF_Document* doc = pdf_page->GetDocument();

// Simplified to plain else:
if (start_char == '<') {
  HandleOpen();
} else {
  HandleClose();
}

// Direct access on variant after establishing invariant:
if (!IsPattern()) {
  SetColorSpace(CPDF_ColorSpace::GetStockCS(CPDF_ColorSpace::Family::kPattern));
}
auto& pattern = std::get<std::unique_ptr<PatternValue>>(color_data_);
pattern->SetPattern(std::move(pattern_obj));
```
