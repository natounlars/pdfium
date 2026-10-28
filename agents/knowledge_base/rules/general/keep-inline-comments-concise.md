---
name: pdfium/keep-inline-comments-concise
description: When writing inline or implementation comments, state concise high-level intent and hazards rather than verbosely detailing codebase cross-references or internal mechanisms
rubric: readability
severity: nit
---

**Rule.** Keep inline and implementation comments concise and focused on
high-level intent or non-obvious rationale (such as preventing a specific
failure mode or hazard). Avoid overly verbose comments detailing
cross-references, sibling method names, or mechanical implementation details
that are readily discoverable by navigating the codebase.

**Why.** Verbose comments detailing cross-references and internal mechanisms
create visual clutter and quickly become stale or inaccurate when referenced
functions are refactored. Concise comments that summarize high-level intent or
safety constraints provide immediate clarity and require less maintenance.

## Examples

Bad:

```cpp
// Skip objects with obj_num exceeding the allowed range, consistent with
// the guards in LoadCrossRefStream() and RebuildCrossRef(). Without this,
// CHECK_LE() in AddNormal()/SetFree()/AddCompressed() can fire on crafted
// XRef table input.
if (obj.obj_num > kMaxObjectNumber) {
  continue;
}
```

Good:

```cpp
// Skip objects with high object numbers to prevent CHECK() failures.
if (obj.obj_num > kMaxObjectNumber) {
  continue;
}
```
