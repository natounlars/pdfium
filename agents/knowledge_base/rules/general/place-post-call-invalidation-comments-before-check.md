---
name: pdfium/place-post-call-invalidation-comments-before-check
description: When documenting post-call validity checks such as potential object invalidation, place the explanatory comment directly before the check rather than before the call.
rubric: readability
severity: nit
---

**Rule.** When adding or modifying comments that explain post-call validity
checks (such as an operation potentially invalidating `this`, observers, or
cached pointers), place the comment immediately above the conditional check or
assertion rather than above the preceding function call.

**Why.** An explanatory comment clarifies the rationale for the subsequent
validity check. Placing the comment before the preceding function call is
misleading because invalidation only occurs after the operation executes, making
it look like a precondition rather than a postcondition check.

## Examples

Bad:

```cpp
// OnMouseExit() may have invalidated |this|.
CPDFSDK_Annot::OnMouseExit(pThis->m_pCaptureWidget, nFlags);
if (!pThis) {
  return;
}
```

Good:

```cpp
CPDFSDK_Annot::OnMouseExit(pThis->m_pCaptureWidget, nFlags);

// OnMouseExit() may have invalidated |this|.
if (!pThis) {
  return;
}
```
