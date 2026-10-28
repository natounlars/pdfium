---
name: pdfium/core/avoid-redundant-keyexist-before-cpdf-dictionary-getters
description: Avoid redundant KeyExist() checks before CPDF_Dictionary getters, and prefer type-specific getters like GetStreamFor() over KeyExist() for positive presence checks
rubric: readability
severity: should_fix
---

**Rule.** When querying values or checking for entries of an expected type in a
CPDF_Dictionary (or dictionary wrappers like FPDFAnnot), do not call KeyExist(),
HasKey(), or FPDFAnnot_HasKey() immediately before or in place of dictionary
getters. Instead:

1. Retrieve the object directly using getters (e.g., GetObjectFor(), GetDirectObjectFor(), GetDictFor(), GetArrayFor(), GetStreamFor(), GetNameFor()) and check the returned pointer or value for null/emptiness, avoiding redundant key lookups.
2. When verifying the positive presence of an entry of a specific expected type (such as a stream or dictionary), call the type-specific getter (e.g., GetStreamFor(), GetDictFor()) rather than KeyExist().

Reserve KeyExist() or HasKey() for negative presence checks (e.g., !dict->KeyExist(...)) or when checking key existence alone without type validation is explicitly required.

**Why.** CPDF_Dictionary getters already encapsulate key lookup and type
verification in a single call, returning nullptr (or an empty/default value) if
the key is missing or of an unexpected type. Calling KeyExist() before a getter
performs duplicate map lookups, while using KeyExist() for positive presence
checks fails to validate the underlying object type.

## Examples

Bad:

```cpp
// Bad: Redundant KeyExist check prior to retrieval
if (dict->KeyExist("Font")) {
  RetainPtr<const CPDF_Dictionary> font = dict->GetDictFor("Font");
  if (font) {
    ProcessFont(font);
  }
}

// Bad: KeyExist check without validating expected stream type
if (dict->KeyExist("FontFile2") && !dict->KeyExist("FontFile3")) {
  return true;
}
```

Good:

```cpp
// Good: Direct retrieval with null check avoids duplicate lookup
RetainPtr<const CPDF_Dictionary> font = dict->GetDictFor("Font");
if (font) {
  ProcessFont(font);
}

// Good: Type-specific getter validates both existence and type
if (dict->GetStreamFor("FontFile2") && !dict->KeyExist("FontFile3")) {
  return true;
}
```
