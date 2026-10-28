---
name: pdfium/name-baseline-measurements-original-not-expected
description: When capturing baseline measurements or states before operations for comparison, name variables original_* or initial_* rather than expected_*
rubric: readability
severity: nit
---

**Rule.** Do not name a baseline measurement expected_* (such as expected_size
or expected_count) when recording pre-existing state before operations to serve
as a comparison baseline. Name baseline variables descriptively using
original_*, initial_*, or baseline_* (such as original_size), reserving
expected_* for target outcomes or invariant expectations.

**Why.** Naming an initial baseline measurement expected_* confuses readers
because it implies a predicted outcome after an operation rather than the
starting state prior to modification. Clear naming distinguishes pre-existing
baselines from assertion targets.

## Examples

Bad:

```cpp
// Capturing baseline state before modifying the string.
const size_t expected_size = GetString().size();
MutateAnnotString();
EXPECT_GT(GetString().size(), expected_size);
```

Good:

```cpp
// Capturing baseline state before modifying the string.
const size_t original_size = GetString().size();
MutateAnnotString();
EXPECT_GT(GetString().size(), original_size);
```
