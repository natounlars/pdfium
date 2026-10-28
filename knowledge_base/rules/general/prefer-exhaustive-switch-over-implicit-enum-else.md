---
name: pdfium/prefer-exhaustive-switch-over-implicit-enum-else
description: When branching on enum values, prefer an exhaustive switch statement or explicit checks over an implicit else fallback to avoid misrouting future enumerators
rubric: readability
severity: should_fix
---

**Rule.** When branching on an enum or enum class value, use an exhaustive
switch statement without a default case or explicit else if checks rather than
an implicit else fallback. Do not assume an enum will always remain binary or
two-valued.

**Why.** Enum types can be expanded with additional enumerators in the future.
An implicit else fallback silently misroutes new enum values to the fallback
branch at runtime, whereas an exhaustive switch statement leverages compiler
diagnostics (-Wswitch) to catch unhandled values at compile time.

## Examples

Bad:

```cpp
if (content == TextContent::kEnglishAndHebrew) {
  PopulateSectionWithEnglishAndHebrew(section);
  section.Rearrange();
  AssertLeftToRightLayoutForEnglishAndHebrew(section);
} else {
  // Implicitly assumes only TextContent::kHebrewAndEnglish exists.
  PopulateSectionWithHebrewAndEnglish(section);
  section.Rearrange();
  AssertRightToLeftLayoutForHebrewAndEnglish(section);
}
```

Good:

```cpp
switch (content) {
  case TextContent::kEnglishAndHebrew:
    PopulateSectionWithEnglishAndHebrew(section);
    section.Rearrange();
    AssertLeftToRightLayoutForEnglishAndHebrew(section);
    break;
  case TextContent::kHebrewAndEnglish:
    PopulateSectionWithHebrewAndEnglish(section);
    section.Rearrange();
    AssertRightToLeftLayoutForHebrewAndEnglish(section);
    break;
}
```
