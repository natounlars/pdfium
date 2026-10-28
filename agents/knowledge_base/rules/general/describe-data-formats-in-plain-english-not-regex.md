---
name: pdfium/describe-data-formats-in-plain-english-not-regex
description: When writing doc comments describing output formats or string syntax, explain format rules in plain English rather than embedding raw regular expressions
rubric: readability
severity: nit
---

**Rule.** In doc comments, describe data formatting, string syntax, or output
representations in plain English explaining their intended domain rules and
suitability rather than embedding raw regular expressions. Reserve dense regex
patterns for implementation code or test assertions.

**Why.** Doc comments are written for human readers and maintainers who need to
understand semantic domain requirements and intended usage. Raw regular
expressions are difficult to parse mentally, prone to drift, and obscure the
high-level intent or domain suitability of the format.

## Examples

Bad:

```cpp
// Writes `value` to `stream` as a decimal string in the form
// `[-]?([0-9]*\.)?[0-9]+`. Does not use scientific notation. Omits leading
// zeroes.
std::ostream& WriteFloat(std::ostream& stream, float value);
```

Good:

```cpp
// Writes `value` to `stream` as a decimal string in a form suitable for use in
// a PDF content stream. Does not use scientific notation. Omits leading zeroes.
std::ostream& WriteFloat(std::ostream& stream, float value);
```
