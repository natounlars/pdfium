---
name: pdfium/fpdfsdk/check-delete-page-return-value-before-updating-state
description: When calling CPDF_Document::DeletePage or fallible document mutation methods, verify a non-zero return value before updating state counters or page lists
rubric: correctness
severity: should_fix
---

**Rule.** Verify the success of document operations (such as checking that
CPDF_Document::DeletePage() returned a non-zero object number) before updating
internal tracking state, resizing collections, or decrementing counters like
page_count_.

**Why.** CPDF_Document::DeletePage() returns 0 on failure (such as when given an
invalid or out-of-bounds page index). Mutating internal counters or page lists
unconditionally without checking for a non-zero return value corrupts document
state.

## Examples

Bad:

```cpp
uint32_t page_obj_num = pdfdoc_->DeletePage(page_index);
--page_count_;
xfa_page_list_.erase(xfa_page_list_.begin() + page_index);
```

Good:

```cpp
uint32_t page_obj_num = pdfdoc_->DeletePage(page_index);
if (page_obj_num != 0) {
  --page_count_;
  xfa_page_list_.erase(xfa_page_list_.begin() + page_index);
}
```
