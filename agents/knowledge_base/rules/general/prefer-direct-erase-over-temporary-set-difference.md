---
name: pdfium/prefer-direct-erase-over-temporary-set-difference
description: Use std::set_difference for pre-sorted containers like std::set, but call erase() directly when pruning from unsorted sequences to avoid allocating temporary sets
rubric: safety
severity: should_fix
---

**Rule.** When removing elements or computing differences between collections:
1. For two pre-sorted containers (such as std::set or base::flat_set), use standard set algorithms like std::set_difference() or std::set_intersection() with std::inserter() rather than manually iterating and erasing in an O(M log N) loop.
2. When pruning an associative container (such as std::set, std::map, or flat_hash_set) using candidate items from an unsorted sequence (such as a CPDF_Array or std::vector), call erase() directly on the target container during iteration instead of constructing an intermediate temporary set just to invoke std::set_difference. Calling erase() is safe for missing elements, avoids heap allocations and copies, and allows early exit when empty().

**Why.** Using std::set_difference() over pre-sorted containers executes in
linear O(N + M) time and directly expresses set-arithmetic intent. Conversely,
constructing intermediate temporary sets from unsorted collections just to run
std::set_difference introduces unnecessary heap allocations, element
copies/moves, and full-iteration overhead compared to direct in-place erase()
calls.

## Examples

Bad:

```cpp
// Bad Variant 1: Allocating a temporary set from an unsorted sequence just for std::set_difference.
std::set<RetainPtr<const CPDF_Dictionary>> other_annots = CollectPageWidgetAnnots(page_dict.Get());
std::set<RetainPtr<const CPDF_Dictionary>> page_only_annots;
std::ranges::set_difference(widget_annots, other_annots,
                            std::inserter(page_only_annots, page_only_annots.end()));
widget_annots = std::move(page_only_annots);

// Bad Variant 2: Manually looping to erase when both containers are already sorted sets.
for (const auto* item : other_items) {
  items->erase(item);
}
```

Good:

```cpp
// Good Variant 1: Direct in-place erase from an unsorted sequence with early exit.
RetainPtr<const CPDF_Array> annots = page_dict->GetArrayFor(kAnnots);
for (size_t j = 0; j < annots->size() && !widget_annots.empty(); ++j) {
  if (RetainPtr<const CPDF_Dictionary> annot = annots->GetDictAt(j)) {
    widget_annots.erase(annot);
  }
}

// Good Variant 2: Standard set_difference for two existing sorted containers in linear time.
std::set<const Item*> remaining_items;
std::set_difference(items->begin(), items->end(),
                    other_items.begin(), other_items.end(),
                    std::inserter(remaining_items, remaining_items.end()));
*items = std::move(remaining_items);
```
