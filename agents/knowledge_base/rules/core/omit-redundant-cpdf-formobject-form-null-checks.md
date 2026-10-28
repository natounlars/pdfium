---
name: pdfium/core/omit-redundant-cpdf-formobject-form-null-checks
description: When accessing the underlying CPDF_Form via CPDF_FormObject::form(), omit redundant null checks since valid form objects always hold a non-null form.
rubric: readability
severity: should_fix
---

**Rule.** Do not add null checks for `CPDF_FormObject::form()`. Once a
`CPDF_FormObject` pointer is verified to be non-null, its underlying `CPDF_Form`
is guaranteed to be non-null; dereference `form()` directly without checking its
return value.

**Why.** A `CPDF_FormObject` always owns a valid `CPDF_Form` instance that is
initialized during construction and never reset to null. Checking `form()` for
`nullptr` introduces redundant branching and dead error-handling code.

## Examples

Bad:

```cpp
CPDF_FormObject* form_obj = cform_page_object->AsForm();
if (!form_obj) {
  return false;
}
CPDF_PageObjectHolder* object_holder = form_obj->form();
if (!object_holder) {
  return false;
}
```

Good:

```cpp
CPDF_FormObject* form_obj = cform_page_object->AsForm();
if (!form_obj) {
  return false;
}
std::unique_ptr<CPDF_PageObject> removed_object =
    form_obj->form()->RemovePageObject(cpage_object);
```
