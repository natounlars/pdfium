---
name: pdfium/prefer-positive-conditions-over-double-negatives
description: When writing boolean conditionals, branch expressions, or explanatory comments, prefer positive conditions over double negatives and test partitioned categories directly
rubric: readability
severity: should_fix
---

**Rule.** Prefer positive boolean conditions and positively phrased explanatory
comments over double negatives and negated conjunctions. When testing values
against a partitioned set of categories (such as PDF character classes), check
for the targeted categories directly using logical OR (`||`) rather than
checking for the negation of the excluded categories with logical AND (`&&`).

**Why.** Double negatives in conditions and comments increase cognitive load
because readers must mentally invert the logic to understand which cases are
accepted or rejected. Testing partitioned categories directly makes the intended
criteria explicit and less prone to logical inversion errors.

## Examples

Bad:

```cpp
// Don't include characters that aren't other nor numeric.
if (!PDFCharIsOther(cur_char) && !PDFCharIsNumeric(cur_char)) {
  return GetDataToCurrentPosition(start_position);
}
```

Good:

```cpp
// Stop parsing after encountering a whitespace or delimiter.
if (PDFCharIsWhitespace(cur_char) || PDFCharIsDelimiter(cur_char)) {
  return GetDataToCurrentPosition(start_position);
}
```
