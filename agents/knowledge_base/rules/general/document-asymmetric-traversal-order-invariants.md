---
name: pdfium/document-asymmetric-traversal-order-invariants
description: When conditional branches iterate over or process data in differing traversal orders (such as forward vs. reverse loops), add comments explaining the ordering invariants
rubric: readability
severity: nit
---

**Rule.** When conditional branches iterate over, process, or collect data using
asymmetric traversal directions (such as forward order in one branch and reverse
order in another), add an explanatory comment documenting the underlying data
format, ordering conventions, or layout invariants that necessitate the
differing directions.

**Why.** Differing traversal orders across sibling branches look like accidental
inconsistency or logic bugs to readers who lack deep domain knowledge.
Explaining whether data arrives in logical, visual, or reversed order clarifies
developer intent and prevents maintainers from standardizing loops incorrectly.

## Examples

Bad:

```cpp
if (is_actual_text) {
  for (auto [c, info] : fxcrt::Zip(str_span, char_span)) {
    AddCharInfo(c, info, /*is_rtl=*/true);
  }
} else {
  for (size_t i = segment.count; i > 0; --i) {
    AddCharInfo(str_span[i - 1], char_span[i - 1], /*is_rtl=*/true);
  }
}
```

Good:

```cpp
if (is_actual_text) {
  // Since /ActualText strings are already in logical order, pass their
  // characters in forward order instead of reversing them.
  for (auto [c, info] : fxcrt::Zip(str_span, char_span)) {
    AddCharInfo(c, info, /*is_rtl=*/true);
  }
} else {
  for (size_t i = segment.count; i > 0; --i) {
    AddCharInfo(str_span[i - 1], char_span[i - 1], /*is_rtl=*/true);
  }
}
```
