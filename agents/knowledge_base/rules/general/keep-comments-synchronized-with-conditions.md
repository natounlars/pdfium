---
name: pdfium/keep-comments-synchronized-with-conditions
description: When modifying or extending conditional checks or guard expressions with explanatory comments, update inline comments to accurately describe all handled conditions.
rubric: readability
severity: should_fix
---

**Rule.** When adding, modifying, or extending conditional checks, branch
predicates, or guard statements, ensure preceding or accompanying explanatory
comments are updated to accurately reflect all conditions. Do not leave stale,
incomplete, or copy-pasted comments that omit newly added conditions or describe
outdated logic.

**Why.** Outdated or incomplete comments that omit modified conditions mislead
maintainers about the actual control flow and intent, increasing cognitive load
and risking regressions during future refactorings.

## Examples

Bad:

```cpp
// If ctrl key or alt key is pressed, then no action is needed.
if (CPWL_Wnd::IsCTRLKeyDown(nFlags) || CPWL_Wnd::IsMETAKeyDown(nFlags) ||
    CPWL_Wnd::IsALTKeyDown(nFlags)) {
  return false;
}
```

Good:

```cpp
// If ctrl key, meta/cmd key, or alt key is pressed, then no action is needed.
if (CPWL_Wnd::IsCTRLKeyDown(nFlags) || CPWL_Wnd::IsMETAKeyDown(nFlags) ||
    CPWL_Wnd::IsALTKeyDown(nFlags)) {
  return false;
}
```
