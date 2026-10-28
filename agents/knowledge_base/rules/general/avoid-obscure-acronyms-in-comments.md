---
name: pdfium/avoid-obscure-acronyms-in-comments
description: When writing code comments or documentation, avoid obscure, niche, or unexplained acronyms; spell out the full concept, algorithm, or component name
rubric: readability
severity: nit
---

**Rule.** When writing code comments and documentation, avoid obscure, niche, or
unexplained acronyms and initialisms. Spell out the full concept, algorithm,
standard, or component name (such as 'Unicode Bidirectional Algorithm' rather
than 'ICU UBA') on first mention or throughout the explanation.

**Why.** Code comments and documentation are written for future maintainers who
may not be familiar with specialized, niche, or local abbreviations. Spelling
out full algorithm, component, or specification names ensures comments remain
unambiguous, accessible, and easily searchable.

## Examples

Bad:

```cpp
// `kAuto` now uses ICU UBA, which resolves to LTR because the first
// strong character is English.
```

Good:

```cpp
// `kAuto` uses the Unicode Bidirectional Algorithm, which resolves to LTR
// because the first strong character is English.
```
