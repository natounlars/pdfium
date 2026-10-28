---
name: pdfium/consistent-letter-suffixes-in-test-subcase-comments
description: When structuring test sections into letter-suffixed sub-cases in comments, explicitly label the initial sub-case with 'a' rather than leaving it un-suffixed
rubric: readability
severity: nit
---

**Rule.** When dividing a test into letter-suffixed sub-cases or sub-steps in
comments (such as `Test 1a`, `Test 1b`), explicitly label the initial sub-case
with `a` (e.g., `Test 1a`) rather than leaving it un-suffixed (e.g., `Test 1`).
Maintain consistent labeling and indexing across all sub-cases within the group.

**Why.** Omitting the letter suffix on the initial sub-case makes the grouping
ambiguous and obscures that subsequent letter-suffixed cases (like `1b` and
`1c`) belong to the same logical sequence. Consistent lettering clarifies test
structure and grouping.

## Examples

Bad:

```cpp
// Test 1: Empty text (Left)
TestVariableText(..., FX_TXALIGN_LEFT);

// Test 1b: Empty text (Center)
TestVariableText(..., FX_TXALIGN_CENTER);

// Test 1c: Empty text (Right)
TestVariableText(..., FX_TXALIGN_RIGHT);
```

Good:

```cpp
// Test 1a: Empty text (Left)
TestVariableText(..., FX_TXALIGN_LEFT);

// Test 1b: Empty text (Center)
TestVariableText(..., FX_TXALIGN_CENTER);

// Test 1c: Empty text (Right)
TestVariableText(..., FX_TXALIGN_RIGHT);
```
