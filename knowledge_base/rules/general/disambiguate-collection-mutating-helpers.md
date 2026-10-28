---
name: pdfium/disambiguate-collection-mutating-helpers
description: When naming helper functions that mutate in-memory collections alongside domain objects, include the container in the name to disambiguate side effects
rubric: readability
severity: nit
---

**Rule.** When naming helper functions that filter, prune, or mutate an
in-memory collection (such as std::set, std::vector, or std::map) in contexts
involving domain objects (such as CPDF_Document or CPDF_Dictionary), explicitly
specify the target collection in the function name (e.g.,
RemoveSharedWidgetsFromSet or PruneItemsFromVector). Avoid naming helpers
generically after domain concepts (e.g., RemoveWidgetsReferencedByOtherPages)
when only the in-memory collection is modified.

**Why.** Helper functions taking both domain objects and in-memory containers
can easily mislead readers into believing persistent domain structures (like PDF
dictionaries or page trees) are being mutated. Explicitly specifying the target
collection in the function name clarifies the function's side effects and intent
directly at call sites.

## Examples

Bad:

```cpp
// Ambiguous name suggests 'document' or 'page' dictionaries are being mutated.
void RemoveWidgetsReferencedByOtherPages(
    CPDF_Document* document,
    const CPDF_Dictionary* current_page_dict,
    std::set<RetainPtr<const CPDF_Dictionary>>& widget_annots);
```

Good:

```cpp
// Explicit container suffix clarifies that only the in-memory set is mutated.
void RemoveSharedWidgetsFromSet(
    CPDF_Document* document,
    const CPDF_Dictionary* current_page_dict,
    std::set<RetainPtr<const CPDF_Dictionary>>& widget_annots);
```
