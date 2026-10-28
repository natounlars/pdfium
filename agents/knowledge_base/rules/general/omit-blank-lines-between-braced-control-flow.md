---
name: pdfium/omit-blank-lines-between-braced-control-flow
description: When writing consecutive braced control-flow statements or early-return guards, omit superfluous blank lines between adjacent blocks because braces provide clear separation
rubric: readability
severity: nit
---

**Rule.** Do not insert extraneous blank lines between consecutive braced
control-flow statements (such as adjacent early-return or early-continue `if`
blocks). Because all control-flow blocks are enclosed in curly braces, the
braces already provide sufficient visual separation between statements.

**Why.** Superfluous blank lines between adjacent guard clauses add unnecessary
vertical whitespace and visual noise without improving readability, as the
closing and opening braces already delimit each block clearly.

## Examples

Bad:

```cpp
if (!pdfium::Contains(objects_with_refs, objnum)) {
  continue;
}

if (!WriteOldIndirectObject(objnum)) {
  return false;
}
```

Good:

```cpp
if (!pdfium::Contains(objects_with_refs, objnum)) {
  continue;
}
if (!WriteOldIndirectObject(objnum)) {
  return false;
}
```
