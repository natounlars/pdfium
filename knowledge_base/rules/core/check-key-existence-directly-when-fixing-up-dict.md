---
name: pdfium/core/check-key-existence-directly-when-fixing-up-dict
description: When checking if a dictionary key needs initialization or fixup after broad validation, check key existence directly instead of re-evaluating composite validators
rubric: readability
severity: should_fix
---

**Rule.** When checking whether a specific dictionary key needs to be
initialized, populated, or fixed up after broad validation, check directly for
that key's presence (such as !dict->KeyExist(key)) rather than re-evaluating a
composite validation helper whose other invariants have already been asserted.
Reserve composite validation helpers for overall object validation rather than
targeted key inspection.

**Why.** Directly querying key existence makes the intent of the fixup
immediately clear and avoids redundantly re-executing composite validation logic
whose prerequisites have already been asserted. It also prevents masking
unrelated validation failures when only a specific missing attribute is being
populated.

## Examples

Bad:

```cpp
CHECK(IsValidPageDictLoose(mutable_page_dict));
// Fix up if /Type is missing.
if (!IsValidPageDict(mutable_page_dict)) {
  mutable_page_dict->SetNewFor<CPDF_Name>(pdfium::page_object::kType, "Page");
  CHECK(IsValidPageDict(mutable_page_dict));
}
```

Good:

```cpp
CHECK(IsValidPageDictLoose(mutable_page_dict));
// Fix up if /Type is missing.
if (!mutable_page_dict->KeyExist(pdfium::page_object::kType)) {
  mutable_page_dict->SetNewFor<CPDF_Name>(pdfium::page_object::kType, "Page");
  CHECK(IsValidPageDict(mutable_page_dict));
}
```
