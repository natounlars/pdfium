---
name: pdfium/document-spec-intent-for-helper-functions
description: When defining helper functions that perform mechanical or boolean checks, add a comment citing the specification requirement and explaining why fallback values are tolerated
rubric: readability
severity: nit
---

**Rule.** When defining helper functions that perform low-level mechanical
checks or boolean comparisons, add a comment documenting the high-level intent,
citing the relevant specification section or standard requirement (such as ISO
32000), and explaining why fallback or unknown values are tolerated.

**Why.** Function names that describe only raw boolean conditions or mechanical
checks fail to explain the underlying specification requirement or invariant.
Documenting the specification reference and rationale clarifies why the check is
necessary and why specific edge cases or fallback tolerances exist.

## Examples

Bad:

```cpp
bool IsJPXColorSpaceOrUnspecifiedOrUnknown(COLOR_SPACE actual,
                                           COLOR_SPACE expected) {
  return actual == expected || actual == OPJ_CLRSPC_UNSPECIFIED ||
         actual == OPJ_CLRSPC_UNKNOWN;
}
```

Good:

```cpp
// ISO 32000-1:2008 section 7.4.9 says the PDF and JPX colorspaces should have
// the same number of color channels. This helper function checks the
// colorspaces match, but also tolerates unknowns.
bool IsJPXColorSpaceOrUnspecifiedOrUnknown(COLOR_SPACE actual,
                                           COLOR_SPACE expected) {
  return actual == expected || actual == OPJ_CLRSPC_UNSPECIFIED ||
         actual == OPJ_CLRSPC_UNKNOWN;
}
```
