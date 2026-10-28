---
name: pdfium/use-nouns-for-variable-and-parameter-names
description: When naming local variables, member fields, or function parameters, use nouns or noun phrases representing values rather than verbs
rubric: readability
severity: nit
---

**Rule.** Name local variables, member variables, and function parameters using
nouns or noun phrases (such as `rotation` or `rotation_code`) rather than verbs
(such as `rotate`), reserving verbs for function and method names. Ensure
identifiers describe the entity, state, or value represented rather than an
action.

**Why.** Variables and parameters represent values or entities rather than
actions. Using verbs for variables causes confusion with member functions and
deviates from standard naming conventions.

## Examples

Bad:

```cpp
CFX_Matrix GetDisplayMatrix(const FX_RECT& rect, int rotate) const override;
int rotate = page->GetRotation();
```

Good:

```cpp
CFX_Matrix GetDisplayMatrix(const FX_RECT& rect, int rotation) const override;
int rotation = page->GetRotation();
```
