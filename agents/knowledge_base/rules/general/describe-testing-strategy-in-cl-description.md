---
name: pdfium/describe-testing-strategy-in-cl-description
description: When writing CL descriptions, explicitly state the testing strategy, noting whether existing tests were preserved or relocated, new tests added, or manual verification performed
rubric: readability
severity: should_fix
---

**Rule.** In CL descriptions, explicitly state the testing strategy for the
change (such as whether new unit/embedder tests were added, existing test cases
were preserved or moved to a new test file, or manual verification was
performed), particularly when refactoring or migrating existing functionality.
Do not omit test coverage rationale or leave reviewers to guess how behavior
preservation was verified.

**Why.** Explaining the testing strategy and how test coverage was preserved or
updated gives reviewers immediate context to verify regression safety and
documents the verification approach for future debugging and maintenance.

## Examples

Bad:

```cpp
Refactor CFX_AndroidFontInfo to inherit from CFX_FolderFontInfo instead of SystemFontInfoIface, centralizing directory scanning and lazy font matching.
```

Good:

```cpp
Refactor CFX_AndroidFontInfo to inherit from CFX_FolderFontInfo instead of SystemFontInfoIface, centralizing directory scanning and lazy font matching.

Android-specific font heuristics are preserved:
- Existing test cases are preserved and moved into a new unit test file.
- Verified that font enumeration and fallback match existing behavior.
```
