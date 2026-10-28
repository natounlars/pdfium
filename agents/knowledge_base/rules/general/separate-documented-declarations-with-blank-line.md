---
name: pdfium/separate-documented-declarations-with-blank-line
description: When declaring documented methods or functions in headers, separate the documented declaration from subsequent declarations with a blank line to clarify comment scope
rubric: readability
severity: nit
---

**Rule.** In class headers and function declarations, separate a method or
function preceded by a doc comment from subsequent declarations with a blank
line. Do not group an undocumented declaration immediately beneath a documented
one without blank line separation, which makes the comment appear to describe
the entire group.

**Why.** Without a separating blank line, readers scanning a header can easily
misinterpret a single-method doc comment as an umbrella comment applying to all
following declarations.

## Examples

Bad:

```cpp
// Skips whitespace and comment lines. Returns true if `data_` can still be
// parsed, false otherwise.
bool SkipSpacesAndComments();
ByteStringView HandleName(uint32_t start_position);
ByteStringView HandleAngleBrackets(uint32_t start_position);
```

Good:

```cpp
// Skips whitespace and comment lines. Returns true if `data_` can still be
// parsed, false otherwise.
bool SkipSpacesAndComments();

ByteStringView HandleName();
ByteStringView HandleAngleBrackets();
```
