---
name: pdfium/core/check-empty-dictionary-string-before-storing
description: When extracting string attributes or names from CPDF_Dictionary into collections, check !str.IsEmpty() before inserting to handle omitted keys in malformed PDFs
rubric: correctness
severity: should_fix
---

**Rule.** When extracting string attributes or named entities (such as names,
titles, or subtypes) from a CPDF_Dictionary into a collection, check that the
retrieved string is not empty (e.g. !str.IsEmpty()) before storing or using it.
Do not assume required dictionary keys are always present, as malformed PDF
files may omit mandatory keys and methods like GetByteStringFor() return an
empty string for missing entries.

**Why.** Even when a dictionary key is mandatory per the PDF specification,
real-world PDF files can be malformed and omit it. CPDF_Dictionary string
getters return an empty ByteString or WideString when a key is absent, so
omitting an emptiness check causes collections to be populated with blank
entries.

## Examples

Bad:

```cpp
ByteString name = ocg_dict->GetByteStringFor("Name");
ocg_names.push_back(name);
```

Good:

```cpp
ByteString name = ocg_dict->GetByteStringFor("Name");
if (!name.IsEmpty()) {
  ocg_names.push_back(name);
}
```
