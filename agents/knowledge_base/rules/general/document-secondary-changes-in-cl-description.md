---
name: pdfium/document-secondary-changes-in-cl-description
description: When authoring a CL description for changes bundling secondary or defensive fixes, explicitly document and explain all secondary changes alongside the primary focus.
rubric: readability
severity: should_fix
---

**Rule.** Ensure the CL description explicitly documents and explains the full
scope of changes, including any secondary refactorings, defensive fixes, or
coupled cleanups bundled within the CL. Do not describe only the primary focus
when secondary modifications alter behavior, data structures, or object
lifetimes in the same change.

**Why.** A comprehensive CL description clarifies the motivation and context for
secondary changes that might otherwise appear out of scope or unexplained during
review, and provides vital context during future regression triage and git
history archaeology.

## Examples

Bad:

```cpp
CL description:
Update CPDF_FormField ownership to use RetainPtr.

(CL diff also modifies action loop detection sets in CPDFSDK_FormFillEnvironment to retain CPDF_Dictionary objects without explanation.)
```

Good:

```cpp
CL description:
Update CPDF_FormField ownership to use RetainPtr.

Also defensively update action loop detection sets to retain CPDF_Dictionary objects instead of holding raw pointers to prevent false loop detection during form destruction.
```
