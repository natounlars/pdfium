---
name: pdfium/mark-immutable-local-variables-const
description: Qualify unmodified local variables, references, raw pointers, and intermediate aliases with const to document immutability and prevent accidental mutation
rubric: readability
severity: should_fix
---

**Rule.** Declare local variables, intermediate calculation aliases (such as
computed sizes, coordinates, offsets, or spans), references (`const auto&`,
`const T&`), and pointers (`const T*`) as `const` when their values or
pointed-to objects are not modified after initialization. Do not leave local
variables, pointers, or references non-const when they are only read.

**Why.** Marking immutable local variables and read-only pointers or references
as `const` documents intent, clarifies data flow, prevents accidental mutation
or reassignment in subsequent modifications, and adheres to style guidelines
requesting `const` where possible.

## Examples

Bad:

```cpp
// Bad: Non-const immutable local variables and read-only pointers.
float char_left = curpos + char_rect.left * fontsize / 1000;
size_t dest_x_offset = Fx2DSizeOrDie(dest_x, bytes_per_pixel);

CPDF_Array* pOCGs = pOCProperties->GetArrayFor("OCGs");
if (!pOCGs)
  return nullptr;

CPDF_Dictionary* pConfig = pOCProperties->GetDictFor("D");
bool inserted = seen.insert(node).second;
```

Good:

```cpp
// Good: Immutable local variables and read-only pointers declared const.
const float char_left = curpos + char_rect.left * fontsize / 1000;
const size_t dest_x_offset = Fx2DSizeOrDie(dest_x, bytes_per_pixel);

const CPDF_Array* pOCGs = pOCProperties->GetArrayFor("OCGs");
if (!pOCGs)
  return nullptr;

const CPDF_Dictionary* pConfig = pOCProperties->GetDictFor("D");
const bool inserted = seen.insert(node).second;
```
