---
name: pdfium/prefer-type-descriptive-variable-and-parameter-names
description: When declaring variables or function parameters holding specific object types, prefer descriptive names reflecting the concrete type over generic names like obj
rubric: readability
severity: nit
---

**Rule.** Prefer descriptive variable and parameter names that reflect the
concrete object type (such as text_obj, page_obj, or form_obj) over generic
names like obj. Use generic names only when the function operates on fully
generic types or when a naming collision requires disambiguation.

**Why.** Generic variable and parameter names like obj or item are ambiguous,
especially in methods that manipulate multiple object types or class
hierarchies. Concrete type names make code self-documenting and prevent
confusion between different object roles.

## Examples

Bad:

```cpp
CPDF_TextPage::GenerateCharacter CPDF_TextPage::ProcessInsertObject(
    const CPDF_TextObject* obj,
    const CFX_Matrix& form_matrix) {
  if (!obj) {
    return GenerateCharacter::kNone;
  }
```

Good:

```cpp
CPDF_TextPage::GenerateCharacter CPDF_TextPage::ProcessInsertObject(
    const CPDF_TextObject* text_obj,
    const CFX_Matrix& form_matrix) {
  if (!text_obj) {
    return GenerateCharacter::kNone;
  }
```
