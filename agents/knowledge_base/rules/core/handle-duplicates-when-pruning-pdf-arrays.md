---
name: pdfium/core/handle-duplicates-when-pruning-pdf-arrays
description: When removing matching objects from PDF arrays like /Fields or /Kids, remove all duplicates without breaking early after the first match
rubric: correctness
severity: should_fix
---

**Rule.** When removing matching objects from a CPDF_Array (such as AcroForm
/Fields, /Kids, or /Annots collections), do not assume entries are unique or
break early after removing the first match. Iterate in reverse or collect
indices to remove all duplicate matching elements.

**Why.** PDF arrays representing object hierarchies or form fields can contain
duplicate indirect references. Breaking out of an iteration loop upon the first
removal leaves duplicate references intact, causing dangling references,
orphaned objects, or incomplete cleanup.

## Examples

Bad:

```cpp
for (size_t i = 0; i < fields->size(); ++i) {
  RetainPtr<CPDF_Object> obj = fields->GetMutableDirectObjectAt(i);
  if (obj && obj->GetObjNum() == annot_dict->GetObjNum()) {
    fields->RemoveAt(i);
    break;  // Bug: stops after first match, leaving duplicate references intact.
  }
}
```

Good:

```cpp
for (size_t i = fields->size(); i > 0; --i) {
  const size_t field_index = i - 1;
  RetainPtr<CPDF_Dictionary> field = fields->GetMutableDictAt(field_index);
  if (field && pdfium::Contains(widget_annots, field)) {
    fields->RemoveAt(field_index);
  }
}
```
