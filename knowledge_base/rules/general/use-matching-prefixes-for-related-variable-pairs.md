---
name: pdfium/use-matching-prefixes-for-related-variable-pairs
description: When declaring or passing paired variables representing properties of the same entity, use consistent matching prefixes (e.g. run_start, run_length) rather than asymmetric names
rubric: readability
severity: nit
---

**Rule.** When declaring or passing paired or related variables that describe
properties or boundaries of the same entity (such as start and length, begin and
end, or min and max of a run, span, or range), name them with consistent,
matching prefixes (e.g., run_start and run_length, or range_start and
range_length). Do not mix prefixed and unprefixed names or use asymmetric
prefixes (such as logical_start and length).

**Why.** Consistent, matching prefixes across paired variables clarify that they
refer to the same underlying entity and prevent confusion when multiple related
ranges, spans, or representations (such as logical vs. visual) are manipulated
together.

## Examples

Bad:

```cpp
// Asymmetric naming for range boundaries
size_t range_start = 0;
size_t length = 10;

// Mismatched prefixes for run properties
int32_t logical_start = 0;
int32_t length = 0;
UBiDiDirection dir =
    ubidi_getVisualRun(line_bidi.get(), i, &logical_start, &length);
```

Good:

```cpp
// Consistent matching prefixes for range boundaries
size_t range_start = 0;
size_t range_length = 10;

// Symmetrical naming for run properties
int32_t run_start = 0;
int32_t run_length = 0;
UBiDiDirection dir =
    ubidi_getVisualRun(line_bidi.get(), i, &run_start, &run_length);
```
