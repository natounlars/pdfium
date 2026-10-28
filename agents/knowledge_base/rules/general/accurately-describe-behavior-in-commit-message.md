---
name: pdfium/accurately-describe-behavior-in-commit-message
description: When writing CL descriptions, ensure summaries accurately reflect code behavior, return values, and any helper additions, member removals, or secondary cleanups
rubric: readability
severity: should_fix
---

**Rule.** Ensure the commit message and CL description accurately reflect the
implementation details, reasoning, and actual behavior of the changes, including
all possible return values, fallback branches, and side effects. In CL
descriptions for refactoring or encapsulation changes, explicitly document any
non-trivial helper methods, calculations, secondary cleanups, or removals of
unused members and constructors introduced alongside mechanical updates.

**Why.** Inaccurate or incomplete CL descriptions mislead code reviewers and
misrepresent the actual behavior of changes in git history during future
debugging, archeology, or auditing.

## Examples

Bad:

```cpp
// Incomplete return value description:
By only ever returning kDefaultAnsiFontName from GetNativeFontName,
we never call AddWindowsFont in AddNativeFont either.

// Omission of non-trivial methods and cleanups in refactoring:
Encapsulate CPVT_Word
Encapsulates CPVT_Word member variables by making them private and
exposing them via getter methods. Updates all call sites.
```

Good:

```cpp
// Accurate description of return values:
By only ever returning kDefaultAnsiFontName or an empty string from
GetNativeFontName, we never call AddWindowsFont in AddNativeFont either.

// Explicit mention of non-trivial additions and removals:
Encapsulate CPVT_Word
Encapsulates CPVT_Word member variables by making them private and
exposing them via getter methods. Updates all call sites. Introduces
`AscentY()` and `DescentY()` to handle coordinate calculations. Removes
unused WordPlace member variable and respective constructor.
```
