---
name: pdfium/core/core-skip-inactive-page-objects-during-traversal
description: When traversing, querying, or counting page objects in CPDF_PageObjectHolder, CPDF_Page, or CPDF_FormObject, check IsActive() or use GetActivePageObjectCount() to skip inactive objects
rubric: correctness
severity: should_fix
---

**Rule.** When iterating over, querying, or counting page objects in a
`CPDF_PageObjectHolder` (such as `CPDF_Page`, `CPDF_Form`, or nested child
objects within a `CPDF_FormObject`), treat inactive objects as absent:

1. When traversing or iterating page objects (both at the top level and recursively inside `CPDF_FormObject` holders), verify that each object is active with `page_obj->IsActive()` and skip inactive objects.
2. When querying cardinality or checking whether page objects exist for parsing, layout analysis, or extraction, call `GetActivePageObjectCount()` instead of `GetPageObjectCount()`.

Do not include inactive page objects in text extraction, rendering, layout calculations, or content generation unless the routine explicitly manages object active states.

**Why.** Inactive page objects remain retained in `CPDF_PageObjectHolder` object
lists to preserve stable indices for embedders, but they are logically disabled
and excluded from page content. Processing inactive objects or inspecting
`GetPageObjectCount()` includes disabled objects, corrupting page metrics, text
extraction order, layout analysis, rendering output, and object count checks.

## Examples

Bad:

```cpp
// Bad: Traversal does not skip inactive objects, even in nested form holders
void CPDF_TextPage::ProcessFormObject(CPDF_FormObject* form_obj,
                                      const CFX_Matrix& form_matrix) {
  const CPDF_PageObjectHolder* holder = form_obj->form();
  for (auto it = holder->begin(); it != holder->end(); ++it) {
    CPDF_PageObject* page_obj = it->get();
    if (page_obj->IsText()) {
      ProcessTextObject(page_obj->AsText(), form_matrix, holder, it);
    }
  }
}

// Bad: Count check includes logically inactive page objects
if (m_pPageHolder->GetPageObjectCount() != 1) {
  return std::nullopt;
}
```

Good:

```cpp
// Good: Traversal checks IsActive() before processing child objects
void CPDF_TextPage::ProcessFormObject(CPDF_FormObject* form_obj,
                                      const CFX_Matrix& form_matrix) {
  const CPDF_PageObjectHolder* holder = form_obj->form();
  for (auto it = holder->begin(); it != holder->end(); ++it) {
    CPDF_PageObject* page_obj = it->get();
    if (!page_obj->IsActive() || !page_obj->IsText()) {
      continue;
    }
    ProcessTextObject(page_obj->AsText(), form_matrix, holder, it);
  }
}

// Good: Query active count to ignore inactive objects
if (m_pPageHolder->GetActivePageObjectCount() != 1) {
  return std::nullopt;
}
```
