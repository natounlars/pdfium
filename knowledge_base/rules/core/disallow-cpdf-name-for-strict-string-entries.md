---
name: pdfium/core/disallow-cpdf-name-for-strict-string-entries
description: When validating or reading PDF dictionary entries defined strictly as text strings, do not allow CPDF_Name objects unless explicitly permitted by specification
rubric: correctness
severity: should_fix
---

**Rule.** When reading or validating PDF dictionary entries that the PDF
specification defines strictly as text strings (such as /Desc), do not accept or
check for CPDF_Name objects unless the specification explicitly allows names for
that key. Verify only IsString() or use dedicated string accessors rather than
loosely allowing IsName().

**Why.** In the PDF specification (ISO 32000-1), name objects and text strings
are distinct types with different syntax and semantics. Erroneously accepting
CPDF_Name for entries specified strictly as text strings violates specification
semantics and can lead to logic bugs or null dereferences when performing string
operations on name objects.

## Examples

Bad:

```cpp
RetainPtr<const CPDF_Object> object = file_spec_dict->GetObjectFor("Desc");
if (!object || (!object->IsString() && !object->IsName())) {
  return Utf16EncodeMaybeCopyAndReturnLength(WideString(), buffer_span);
}
```

Good:

```cpp
RetainPtr<const CPDF_Object> object = file_spec_dict->GetObjectFor("Desc");
if (!object || !object->IsString()) {
  return Utf16EncodeMaybeCopyAndReturnLength(WideString(), buffer_span);
}
```
