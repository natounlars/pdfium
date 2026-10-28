---
name: pdfium/early-return-null-before-enum-switch
description: When branching on an enum field of a nullable pointer, return early on null first and switch over enum variants instead of chaining if statements
rubric: readability
severity: nit
---

**Rule.** When branching on an enum field or property of a nullable object or
pointer, perform an early return on null first (`if (!ptr) { return ...; }`) and
then use a `switch` statement over the enum variants. Do not chain multiple `if`
statements and `CHECK_EQ` assertions to inspect enum values, nor combine the
null check into the first enum comparison (`if (!ptr || ptr->type == ...)`).

**Why.** Decoupling the pointer null check from enum value dispatch flattens
control flow and avoids mixing existence guards with domain logic. Using a
`switch` statement over enum variants allows the compiler to enforce
exhaustiveness checking for all enum cases, avoiding brittle chained `if` checks
or trailing assertion fallbacks.

## Examples

Bad:

```cpp
const auto* info = m_CrossRefTable->GetObjectInfo(objnum);
if (!info || info->type == ObjectType::kFree) {
  return nullptr;
}
if (info->type == ObjectType::kNormal) {
  return ParseIndirectObjectAt(info->pos, objnum);
}
CHECK_EQ(info->type, ObjectType::kCompressed);
return obj_stream->ParseObject(info->archive_pos, objnum);
```

Good:

```cpp
const auto* info = m_CrossRefTable->GetObjectInfo(objnum);
if (!info) {
  return nullptr;
}
switch (info->type) {
  case ObjectType::kFree:
    return nullptr;
  case ObjectType::kNormal:
    return ParseIndirectObjectAt(info->pos, objnum);
  case ObjectType::kCompressed:
    return obj_stream->ParseObject(info->archive_pos, objnum);
}
```
