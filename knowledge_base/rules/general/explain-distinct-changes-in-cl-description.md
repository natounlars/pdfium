---
name: pdfium/explain-distinct-changes-in-cl-description
description: 'When writing commit messages, describe all distinct changes in the description body and keep Bug: trailers synchronized with actually addressed bugs'
rubric: readability
severity: should_fix
---

**Rule.** In commit messages and CL descriptions, explicitly describe all
distinct behavioral, structural, or helper modifications made across the patch
rather than only the primary fix. Additionally, keep the `Bug:` (or `Fixed:`)
trailer strictly synchronized with the change by listing every bug ID resolved
or addressed (such as those from removed or updated `TODO(crbug.com/...)`
comments) and removing any bug numbers that the patch no longer attempts to fix.

**Why.** Reviewers and future maintainers rely on commit descriptions and git
log history to understand the intent behind all modified functions and
accurately track associated issues. Omitting secondary fixes leaves changes
unexplained, while missing or extraneous bug IDs in trailers lead to untracked
resolutions, incorrect bug-tracker associations, or premature issue closures.

## Examples

Bad:

```cpp
// 1. Omitting secondary fixes from description:
Remove character width check from cpdf_textpage.cpp

This CL removes the character width check to fix bugs in tests such as
FPDFTextEmbedderTest.Bug921.

// 2. Omitting resolved TODO bugs or retaining unaddressed bugs in trailers:
Bug: 444176962, 40643656
(where resolved TODO bug 42270780 is missing, and bug 40643656 is not addressed)
```

Good:

```cpp
// 1. Explicitly describing all distinct logic and helper edits:
Remove character width check from cpdf_textpage.cpp

This CL removes the character width check to fix bugs in tests such as
FPDFTextEmbedderTest.Bug921.

Additionally, update CPDF_TextPage::CloseTempLine() to avoid incorrectly
counting extra whitespace characters when finalizing the line.

// 2. Keeping Bug: trailers strictly synchronized with actually addressed bugs:
Bug: 42270780, 444176962, 485816033
(including all resolved TODO bugs and omitting unaddressed bugs)
```
