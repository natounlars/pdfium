---
name: pdfium/separate-words-and-acronyms-with-underscores-in-snake-case
description: When naming variables or data members in snake_case, separate distinct words, acronyms, and alphanumeric tokens with underscores rather than concatenating them
rubric: readability
severity: nit
---

**Rule.** When naming variables, parameters, or data members in `snake_case`,
separate all distinct words, acronyms, and alphanumeric components (such as
standards numbers or abbreviations) with underscores rather than concatenating
them together into a single token (e.g., use `iso88591_encoding_` rather than
`iso88591encoding_`).

**Why.** Concatenating distinct words or alphanumeric tokens together without
separating underscores reduces readability and violates the snake_case
convention where individual words and tokens are delimited by underscores.

## Examples

Bad:

```cpp
// Bad: 'iso88591' and 'encoding' concatenated without an underscore.
bool has_characters_outside_iso88591encoding_ = false;
int utf8length = 0;
```

Good:

```cpp
// Good: Distinct alphanumeric tokens and words separated with underscores.
bool has_characters_outside_iso88591_encoding_ = false;
int utf8_length = 0;
```
