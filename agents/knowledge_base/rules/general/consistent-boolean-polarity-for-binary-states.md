---
name: pdfium/consistent-boolean-polarity-for-binary-states
description: When representing binary states or directions, use a single canonical boolean polarity across structs, accessors, and local variables rather than alternating opposites
rubric: readability
severity: nit
---

**Rule.** When representing a binary state or directional concept (such as text
direction, visibility, or feature enablement), consistently standardize on a
single canonical boolean polarity (e.g., `is_rtl` rather than alternating
between `is_rtl` and `is_ltr`) across structs, class member accessors, function
parameters, and local variables. Avoid introducing inverse-polarity boolean
flags or inverted helper predicates for the same concept within the same module
or workflow.

**Why.** Alternating between opposing boolean polarities (e.g., `is_rtl` in some
places and `is_ltr` in others) increases cognitive overhead and leads to
negation errors or double negatives during logical evaluation. Standardizing on
a single canonical polarity keeps interfaces coherent and simplifies conditional
logic.

## Examples

Bad:

```cpp
// Mixing is_ltr and is_rtl across types and local checks.
bool is_ltr = true;
if (iterator->GetWord(word)) {
  is_ltr = word.direction() == WordDirection::kLeftToRight;
}
if (use_continuous_formatting && is_ltr) {
  // ...
}
```

Good:

```cpp
// Consistently using canonical is_rtl across accessors and variables.
bool has_word = iterator->GetWord(word);
bool is_rtl = has_word && word.is_rtl();
if (use_continuous_formatting && !is_rtl) {
  // ...
}
```
