---
name: pdfium/disambiguate-entity-references-in-comments
description: When writing comments that compare or relate multiple entities or layers, avoid ambiguous pronouns like 'its' and explicitly name each entity.
rubric: readability
severity: nit
---

**Rule.** When explaining relationships or property comparisons between multiple
entities, formats, or layers in comments, avoid ambiguous pronouns such as 'it',
'its', 'this', or 'that'. Explicitly name each distinct entity (e.g. 'the PDF
color space' vs. 'the JPX image') so readers can unambiguously identify which
object is being referenced.

**Why.** Using pronouns like 'its' or 'it' when multiple distinct objects or
layers are under discussion introduces ambiguity, forcing readers to guess which
entity possesses the referenced property or state.

## Examples

Bad:

```cpp
// The channel count of a JPX image can be different from its color space's
// component count.
```

Good:

```cpp
// The channel count of a JPX image can be different from the PDF color
// space's component count.
```
