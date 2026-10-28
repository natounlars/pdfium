---
name: pdfium/use-file-scoped-type-aliases-in-cpp
description: When repeatedly referencing verbose nested types or long namespaced names in .cpp files, introduce file-scoped using type aliases near the top of the file
rubric: readability
severity: nit
---

**Rule.** In .cpp and .cc implementation files, introduce file-scoped using type
aliases near the top of the file (after #include directives) when repeatedly
referencing verbose nested types or long namespaced names. Avoid repeatedly
writing verbose class or namespace qualifications across method signatures and
function bodies throughout the file.

**Why.** Defining file-scoped type aliases near the top of implementation files
improves readability and reduces line clutter from repetitive nested qualifiers,
without leaking convenience aliases into header interfaces or public namespaces.

## Examples

Bad:

```cpp
CPDF_CrossRefTable::ObjectType CPDF_Parser::GetObjectType(uint32_t objnum) const {
  const auto* info = m_CrossRefTable->GetObjectInfo(objnum);
  return info ? info->type : CPDF_CrossRefTable::ObjectType::kFree;
}
```

Good:

```cpp
using ObjectType = CPDF_CrossRefTable::ObjectType;
using ObjectInfo = CPDF_CrossRefTable::ObjectInfo;

ObjectType CPDF_Parser::GetObjectType(uint32_t objnum) const {
  const auto* info = m_CrossRefTable->GetObjectInfo(objnum);
  return info ? info->type : ObjectType::kFree;
}
```
