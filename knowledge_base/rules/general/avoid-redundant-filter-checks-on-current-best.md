---
name: pdfium/avoid-redundant-filter-checks-on-current-best
description: When comparing candidate items against an established best match in search or comparator helpers, avoid redundantly re-evaluating filter criteria on current_best
rubric: readability
severity: should_fix
---

**Rule.** In candidate-matching and comparator helpers (such as
`IsBetterMatch`), do not redundantly re-check whether `current_best` satisfies
filter criteria (such as name matching or flag prerequisites). Any non-null
`current_best` is guaranteed to have already satisfied all filtering
requirements when it was selected in the search loop.

**Why.** Iterative search loops only assign `current_best` after a candidate has
passed all required filter predicates. Re-evaluating those same filter
conditions on `current_best` during subsequent candidate comparisons creates
dead logic and clutters comparator implementations.

## Examples

Bad:

```cpp
if (must_match_name) {
  if (candidate->face_name_ != family &&
      !FindFamilyNameMatch(family_view, candidate->face_name_)) {
    return false;
  }
  if (current_best) {
    bool current_best_matches =
        (current_best->face_name_ == family ||
         FindFamilyNameMatch(family_view, current_best->face_name_));
    if (current_best_matches) {
      return candidate_score > current_best_score;
    }
  }
  return true;
}
```

Good:

```cpp
if (must_match_name) {
  if (candidate->face_name_ != family &&
      !FindFamilyNameMatch(family_view, candidate->face_name_)) {
    return false;
  }
  if (current_best) {
    return candidate_score > current_best_score;
  }
  return true;
}
```
