---
name: pdfium/document-non-obvious-early-returns
description: When an early return produces a non-obvious result, such as returning success on a no-op path, add an explanatory comment
rubric: readability
severity: nit
---

**Rule.** When an early return yields a non-obvious return value—such as
returning true or success on a no-op bailout path, or returning differing status
codes across sibling exit branches—add an explanatory code comment clarifying
why that specific value is returned. Do not leave counter-intuitive early return
values or silent success exits unexplained.

**Why.** Returning success on a no-op path or returning contrasting status codes
across early exits can appear buggy or counter-intuitive to reviewers and future
maintainers unless the intent is explicitly documented.

## Examples

Bad:

```cpp
CXFA_ViewRecord* record = GetCurrentViewRecord();
if (!record) {
  return true;
}
```

Good:

```cpp
CXFA_ViewRecord* record = GetCurrentViewRecord();
if (!record) {
  // If no view record exists, there is no active container to update.
  // Return true to skip submission but allow processing to continue.
  return true;
}
```
