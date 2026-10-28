---
name: pdfium/avoid-redundant-qualifiers-in-names
description: When naming functions, helpers, or unit tests, avoid adding redundant qualifiers like Mixed or Combined when the identifier already explicitly names the combined elements
rubric: readability
severity: nit
---

**Rule.** Do not include redundant descriptive qualifiers (such as `Mixed`,
`Combined`, or `Both`) in function, helper, or test identifiers when the name
already explicitly specifies the constituent elements or conditions (e.g.,
`EnglishAndHebrew`). Keep identifiers concise by relying on the concrete
components to convey the combination.

**Why.** Redundant qualifiers add visual clutter without providing
distinguishing value or clarity when the identifier already names the specific
components or scenarios being exercised.

## Examples

Bad:

```cpp
void PopulateSectionWithMixedEnglishAndHebrew(CPVT_Section& section);

TEST_F(CPVT_SectionTest, OutputLines_MixedEnglishAndHebrew_AutoDirection) {
  // ...
}
```

Good:

```cpp
void PopulateSectionWithEnglishAndHebrew(CPVT_Section& section);

TEST_F(CPVT_SectionTest, OutputLines_EnglishAndHebrew_AutoDirection) {
  // ...
}
```
