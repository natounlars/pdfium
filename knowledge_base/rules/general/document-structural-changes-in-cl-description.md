---
name: pdfium/document-structural-changes-in-cl-description
description: When refactoring code structure, moving files, or splitting GN build targets, explain the reorganization and architectural rationale in the CL description
rubric: readability
severity: should_fix
---

**Rule.** Document non-obvious refactorings, structural reorganizations, file
moves, or build-target splits in the CL description. When splitting a GN build
target or moving helper utilities across targets (such as to break circular
dependencies), explicitly state the architectural reason in the commit message
body.

**Why.** Reviewers and future readers inspecting git history need context for
structural reorganizations and build-target splits that accompany a feature or
bug fix. Documenting why files or targets were split or relocated prevents
reviewer confusion and preserves architectural rationale in version control.

## Examples

Bad:

```cpp
Convert floats to string better in CPDF_Number::WriteTo()

Change to use WriteFloat() instead, technical rationale omitted.

Some tests have floats in PDFs that change slightly...
```

Good:

```cpp
Convert floats to string better in CPDF_Number::WriteTo()

To use WriteFloat() in core/fpdfapi/parser, split it into its own build
target to avoid circular dependencies.

Change to use WriteFloat() instead, which will write the float value to
string as-is with all necessary digits.

Some tests have floats in PDFs that change slightly...
```
