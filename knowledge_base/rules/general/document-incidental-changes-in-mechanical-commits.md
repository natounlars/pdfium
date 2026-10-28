---
name: pdfium/document-incidental-changes-in-mechanical-commits
description: When including incidental drive-by improvements or parameter adjustments in an otherwise mechanical or mass-renaming CL, explicitly document those extra changes in the commit description
rubric: readability
severity: nit
---

**Rule.** When bundling incidental drive-by improvements, cleanups, or parameter
adjustments into an otherwise mechanical refactoring or mass-renaming change,
explicitly call out those additional non-mechanical changes in the CL
description. Keep mechanical edits easy to audit by ensuring reviewers are
alerted to any interface, lifetime, or behavioral modifications.

**Why.** Reviewers often skim large mechanical refactorings and mass renames
under the assumption that semantics and interfaces remain unchanged.
Undocumented drive-by edits (such as switching pointer parameters to references
or altering type conversions) can easily slip past review and introduce subtle
bugs.

## Examples

Bad:

```cpp
Rename variables in fpdf_edittext.cpp to follow style guide

Mass rename variables to match style conventions.
```

Good:

```cpp
Rename variables in fpdf_edittext.cpp to follow style guide

Mass rename variables to match style conventions.
Also pass string stream buffers by reference instead of pointer.
```
